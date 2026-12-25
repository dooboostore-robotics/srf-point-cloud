#include "srf_point_cloud/nodes/depth_to_point_cloud_node.hpp"

#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

#include "srf_engine/cloud_io.hpp"
#include "srf_engine/qos.hpp"

namespace srf_point_cloud {

DepthToPointCloudNode::DepthToPointCloudNode(srf_engine::Context& context, std::string name, std::map<std::string, srf_engine::ParamValue> parameters)
    : Node(context, std::move(name), std::move(parameters)) {
  const srf_engine::msgs::rcl_interfaces::ParameterDescriptor read_only{.read_only = true};
  const std::string depth_topic = declare_parameter<std::string>("depth_topic", "camera/depth/image_rect_raw", read_only);
  std::string camera_info_topic = declare_parameter<std::string>("camera_info_topic", "", read_only);
  const std::string output_topic = declare_parameter<std::string>("output_topic", srf_engine::POINTS_TOPIC_NAME, read_only);
  decimation_ = declare_parameter<std::int64_t>("decimation", 1, [](const std::int64_t& n) { return n >= 1; });
  const std::int64_t width = declare_parameter<std::int64_t>("width", 0, read_only), height = declare_parameter<std::int64_t>("height", 0, read_only);
  const double fx = declare_parameter<double>("fx", 0.0, read_only), fy = declare_parameter<double>("fy", 0.0, read_only);
  const double cx = declare_parameter<double>("cx", 0.0, read_only), cy = declare_parameter<double>("cy", 0.0, read_only);

  publisher_ = create_publisher<srf_engine::msgs::PointCloud2>(output_topic, srf_engine::QOS_SENSOR_DATA);
  if (width != 0 || height != 0 || fx != 0.0 || fy != 0.0 || cx != 0.0 || cy != 0.0) {
    if (width <= 0 || height <= 0 || !(fx > 0.0) || !(fy > 0.0) || !(cx > 0.0) || !(cy > 0.0))
      throw std::invalid_argument("DepthToPointCloudNode: 렌즈 값은 width · height · fx · fy · cx · cy 를 다 준다 (모두 0 이면 camera_info 를 받는다)");
    camera_.width = static_cast<std::uint32_t>(width), camera_.height = static_cast<std::uint32_t>(height);
    camera_.k = {fx, 0.0, cx, 0.0, fy, cy, 0.0, 0.0, 1.0};
    camera_info_topic = "파라미터";
  } else {
    // ROS image_transport: camera_info 는 영상 토픽 옆에 있다
    if (const auto slash = depth_topic.rfind('/'); camera_info_topic.empty()) camera_info_topic = (slash == std::string::npos ? "" : depth_topic.substr(0, slash + 1)) + "camera_info";
    camera_info_subscription_ = subscribe<srf_engine::msgs::CameraInfo>(
        camera_info_topic, [this](const srf_engine::msgs::CameraInfo& info) { camera_ = info; }, srf_engine::QOS_SENSOR_DATA);
  }
  depth_subscription_ = subscribe<srf_engine::msgs::Image>(depth_topic, [this](const srf_engine::msgs::Image& depth) { on_depth(depth); }, srf_engine::QOS_SENSOR_DATA);
  logger().info("DepthToPointCloudNode: %s → %s (렌즈 값: %s)", depth_topic.c_str(), output_topic.c_str(), camera_info_topic.c_str());
}

DepthToPointCloudNode::~DepthToPointCloudNode() {
  shutdown();  // 구독이 아래 멤버를 더 만지지 못하게
}

void DepthToPointCloudNode::on_depth(const srf_engine::msgs::Image& depth) {
  const double fx = camera_.k[0], fy = camera_.k[4], cx = camera_.k[2], cy = camera_.k[5];
  if (!(fx > 0.0) || !(fy > 0.0)) return logger().warn_throttle(5.0, "렌즈 값 (camera_info) 이 아직 없다: 점을 만들지 않는다");
  if (depth.width != camera_.width || depth.height != camera_.height)
    return logger().warn_throttle(5.0, "깊이 영상 (%u×%u) 과 렌즈 값 (%u×%u) 의 크기가 다르다: 점을 만들지 않는다", depth.width, depth.height, camera_.width, camera_.height);
  const bool meters = depth.encoding == "32FC1";
  const std::size_t bytes = meters ? 4 : 2, step = depth.step != 0 ? depth.step : depth.width * bytes;
  if ((!meters && depth.encoding != "16UC1") || step < depth.width * bytes || depth.data.size() < step * depth.height)
    return logger().warn_throttle(5.0, "읽을 수 없는 깊이 영상 (%s, %zu 바이트): 16UC1 · 32FC1 만", depth.encoding.c_str(), depth.data.size());

  const auto every = static_cast<std::size_t>(decimation_.value());
  std::vector<std::array<float, 3>> points;
  points.reserve((depth.width / every + 1) * (depth.height / every + 1));
  for (std::size_t v = 0; v < depth.height; v += every) {
    const std::uint8_t* row = depth.data.data() + v * step;
    const double y = (static_cast<double>(v) - cy) / fy;
    for (std::size_t u = 0; u < depth.width; u += every) {
      double z = 0.0;
      if (meters) {
        float m = 0.0F;
        std::memcpy(&m, row + u * 4, 4);
        z = m;
      } else {
        std::uint16_t mm = 0;
        std::memcpy(&mm, row + u * 2, 2);
        z = mm * 0.001;
      }
      if (!(z > 0.0) || !std::isfinite(z)) continue;
      points.push_back({static_cast<float>((static_cast<double>(u) - cx) / fx * z), static_cast<float>(y * z), static_cast<float>(z)});
    }
  }
  publisher_.publish(srf_engine::make_cloud(points, {}, depth.header.frame_id, depth.header.stamp));
}

}  // namespace srf_point_cloud
