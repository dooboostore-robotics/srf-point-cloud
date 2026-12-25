#pragma once

// depth_to_point_cloud: 깊이 영상 → 점 구름 (ROS 2 depth_image_proc 의 point_cloud_xyz 와 같은 자리). 점 구름보다 깊이 영상이 훨씬 작아서
//   (640×360: 점 하나 16 바이트 → 화소 하나 2 바이트) 깊이로 받아 쓰는 쪽에서 점을 만든다.
//
//   받는 것   <depth_topic> Image — 16UC1 (mm) · 32FC1 (m), 왜곡을 편 영상. 0 · NaN = 못 잰 화소 (점을 안 낸다)
//             <camera_info_topic> CameraInfo — k 만 쓴다. fx 를 주면 받지 않는다
//   내는 것   <output_topic> PointCloud2 — 깊이 영상의 frame · stamp 그대로, 필드 x · y · z · rgb (깊이에는 색이 없다: 회색)
//   렌즈 값이 없거나 영상과 크기가 다르면 점을 내지 않고 경고한다 (틀린 값은 휜 점이 된다).
//
// Parameters (defaults; decimation 말고는 읽기 전용):
//   depth_topic "camera/depth/image_rect_raw", camera_info_topic "" (= depth_topic 옆의 camera_info), output_topic "points",
//   decimation 1 (가로 · 세로 N 화소마다 하나),
//   width 0, height 0, fx 0.0, fy 0.0, cx 0.0, cy 0.0 — camera_info 를 안 보내는 카메라의 렌즈 값 (px): 줄 때는 여섯을 다 준다
#include <cstdint>
#include <map>
#include <string>

#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"

namespace srf_point_cloud {

class DepthToPointCloudNode final : public srf_engine::Node {
 public:
  explicit DepthToPointCloudNode(srf_engine::Context& context, std::string name = "depth_to_point_cloud",
                                 std::map<std::string, srf_engine::ParamValue> parameters = {});
  ~DepthToPointCloudNode() override;
  DepthToPointCloudNode(const DepthToPointCloudNode&) = delete;
  DepthToPointCloudNode& operator=(const DepthToPointCloudNode&) = delete;

 private:
  void on_depth(const srf_engine::msgs::Image& depth);

  srf_engine::msgs::CameraInfo camera_;  // k[0] == 0: 아직 모른다
  srf_engine::Parameter<std::int64_t> decimation_;
  srf_engine::Publisher<srf_engine::msgs::PointCloud2> publisher_;
  srf_engine::Subscription<srf_engine::msgs::CameraInfo> camera_info_subscription_;
  srf_engine::Subscription<srf_engine::msgs::Image> depth_subscription_;
};

}  // namespace srf_point_cloud
