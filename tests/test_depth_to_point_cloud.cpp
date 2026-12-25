// DepthToPointCloudNode (depth_to_point_cloud): 화소 → 점의 기하, 16UC1 · 32FC1, 줄 끝 채움 (step), decimation, 렌즈 값이 없거나 크기가 다르면 안 낸다
#include <chrono>
#include <cstring>
#include <limits>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "srf_engine/cloud_io.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/node.hpp"
#include "srf_point_cloud/nodes/depth_to_point_cloud_node.hpp"
#include "test_framework.hpp"

namespace {
using namespace srf_engine;
using Params = std::map<std::string, ParamValue>;

const Params kLens{{"width", std::int64_t{4}}, {"height", std::int64_t{2}}, {"fx", 2.0}, {"fy", 4.0}, {"cx", 1.0}, {"cy", 0.5}};

template <typename T>
msgs::Image image(const std::string& encoding, const std::vector<T>& pixels, std::uint32_t padding = 0) {  // 4×2
  msgs::Image depth;
  depth.header = {12.5, "optical"};
  depth.width = 4, depth.height = 2, depth.encoding = encoding, depth.step = 4 * sizeof(T) + padding;
  depth.data.assign(depth.step * 2, 0xff);
  for (std::size_t v = 0; v < 2; ++v) std::memcpy(depth.data.data() + v * depth.step, pixels.data() + v * 4, 4 * sizeof(T));
  return depth;
}

struct Rig {
  Context context;
  Node io{context, "io"};
  std::vector<msgs::PointCloud2> out;
  Subscription<msgs::PointCloud2> sub = io.subscribe<msgs::PointCloud2>("points", [this](const msgs::PointCloud2& m) { out.push_back(m); });
  srf_point_cloud::DepthToPointCloudNode node;
  explicit Rig(Params parameters) : node(context, "depth_to_point_cloud", std::move(parameters)) {}
  std::vector<std::array<float, 3>> send(const msgs::Image& depth) {
    out.clear();
    io.publish("camera/depth/image_rect_raw", depth);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::vector<std::array<float, 3>> points;
    std::vector<std::array<std::uint8_t, 3>> colors;
    if (!out.empty()) CHECK(read_cloud(out.back(), points, colors));
    return points;
  }
};

void check_points(const std::vector<std::array<float, 3>>& got) {  // 화소 (3, 0) 2 m · (1, 1) 1 m
  CHECK_EQ(got.size(), std::size_t{2});
  if (got.size() != 2) return;
  CHECK_NEAR(got[0][0], 2.0, 1e-5), CHECK_NEAR(got[0][1], -0.25, 1e-5), CHECK_NEAR(got[0][2], 2.0, 1e-5);
  CHECK_NEAR(got[1][0], 0.0, 1e-5), CHECK_NEAR(got[1][1], 0.125, 1e-5), CHECK_NEAR(got[1][2], 1.0, 1e-5);
}
}  // namespace

SRF_TEST(depth_to_point_cloud_reads_millimetres_and_metres) {
  Rig rig(kLens);
  check_points(rig.send(image<std::uint16_t>("16UC1", {0, 0, 0, 2000, 0, 1000, 0, 0}, 6)));
  CHECK(!rig.out.empty() && rig.out.back().header.stamp == 12.5 && rig.out.back().header.frame_id == "optical");
  check_points(rig.send(image<float>("32FC1", {0.0F, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 2.0F, 0.0F, 1.0F, -1.0F, 0.0F})));
}

SRF_TEST(depth_to_point_cloud_decimates_rows_and_columns) {
  auto parameters = kLens;
  parameters["decimation"] = std::int64_t{2};
  Rig rig(parameters);
  CHECK_EQ(rig.send(image<std::uint16_t>("16UC1", std::vector<std::uint16_t>(8, 1000))).size(), std::size_t{2});  // (0, 0) · (2, 0)
}

SRF_TEST(depth_to_point_cloud_takes_the_lens_from_camera_info) {
  Rig rig({});
  const auto depth = image<std::uint16_t>("16UC1", {0, 0, 0, 2000, 0, 1000, 0, 0});
  rig.send(depth);
  CHECK(rig.out.empty());  // 렌즈 값을 아직 모른다
  msgs::CameraInfo info;
  info.width = 8, info.height = 4, info.k = {2.0, 0.0, 1.0, 0.0, 4.0, 0.5, 0.0, 0.0, 1.0};
  rig.io.publish("camera/depth/camera_info", info);
  rig.send(depth);
  CHECK(rig.out.empty());  // 다른 크기의 값이다
  info.width = 4, info.height = 2;
  rig.io.publish("camera/depth/camera_info", info);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  check_points(rig.send(depth));
}

SRF_TEST(depth_to_point_cloud_rejects_half_a_lens_and_broken_images) {
  Context context;
  bool thrown = false;
  try {
    srf_point_cloud::DepthToPointCloudNode node(context, "half", {{"fx", 2.0}});
  } catch (const std::invalid_argument&) {
    thrown = true;
  }
  CHECK(thrown);
  Rig rig(kLens);
  auto depth = image<std::uint16_t>("16UC1", std::vector<std::uint16_t>(8, 1000));
  depth.data.pop_back();
  rig.send(depth);
  CHECK(rig.out.empty());
  rig.send(image<std::uint16_t>("mono16", std::vector<std::uint16_t>(8, 1000)));
  CHECK(rig.out.empty());
}
