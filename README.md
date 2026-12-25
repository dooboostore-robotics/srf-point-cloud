English · [한국어](README_KO.md)

# srf-point-cloud — point cloud nodes

**Four cameras. One view.** It puts the points of several cameras into one cloud, in one frame, at one moment. [See it on the site](https://dooboostore-robotics.github.io/package/srf-point-cloud).

![Points of four cameras, first apart, then as one cloud](docs/images/front/hero.gif)

*Four depth cameras of a simulated robot, before and after merging.*

| One topic to read | Moving robot, same moment | Every point stays |
|---|---|---|
| Mapping and SLAM read `points` and need not know how many cameras there are. | Pictures taken a little apart are moved to the same time with TF. | It collects the points and averages nothing. Each point can remember which camera saw it. |

## Try it: front and rear

Two points from the camera in front, one from the camera at the back:

```text
3 points in base_link
```

```cpp
#include <cstdio>
#include <thread>
#include "srf_engine/cloud_io.hpp"
#include "srf_engine/math.hpp"
#include "srf_point_cloud/nodes/point_cloud_merge_node.hpp"

int main() {
  using srf_engine::make_cloud, srf_engine::math::from_yaw;
  srf_engine::Context context;
  srf_point_cloud::PointCloudMergeNode merge(context, "point_cloud_merge",
      {{"input_topics", std::vector<std::string>{"front", "rear"}},
       {"fixed_frame", std::string("")}});  // the robot stands still
  srf_engine::Node node(context, "cameras");
  node.subscribe<srf_engine::msgs::PointCloud2>("points", [](const auto& cloud) {
    std::printf("%u points in %s\n", cloud.width, cloud.header.frame_id.c_str());
  });
  srf_tf::StaticTransformBroadcaster mounts(node);  // one camera looks ahead, one back
  const auto ahead = from_yaw(0.0), back = from_yaw(3.1416);
  mounts.send_transform({{0.0, "base_link"}, "front_cam", {{0.1, 0.0, 0.3}, ahead}});
  mounts.send_transform({{0.0, "base_link"}, "rear_cam", {{-0.1, 0.0, 0.3}, back}});
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  const double now = node.now();
  node.publish("front", make_cloud({{1.0F, 0.0F, 0.0F}, {1.0F, 0.2F, 0.0F}}, {},
                                 "front_cam", now));
  node.publish("rear", make_cloud({{2.0F, 0.0F, 0.0F}}, {}, "rear_cam", now));
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
}
```

The points are made up here. Speed and accuracy with real cameras have not been measured yet. Build it as in [Build](#build).

## What is inside

> **Summary**: Takes the point clouds of several sensors and makes one new cloud. **point_cloud_merge** puts them in one frame at one time, so that the nodes after it (reconstruction, ICP, SLAM) read a single topic. It collects the points and averages nothing; [srf-imu](https://github.com/dooboostore-robotics/srf-imu) does the same for IMUs, with a weighted average.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): one static library, `srf_point_cloud` (CMake target `srf_point_cloud::srf_point_cloud`), built on [srf-engine](https://github.com/dooboostore-robotics/srf-engine) and [srf-tf](https://github.com/dooboostore-robotics/srf-tf). Moved out of [srf-point-cloud-reconstruction](https://github.com/dooboostore-robotics/srf-point-cloud-reconstruction); topics and parameters are unchanged.

| Header | Contents |
|---|---|
| `srf_point_cloud/nodes/point_cloud_merge_node.hpp` | `PointCloudMergeNode` — [docs](docs/point_cloud_merge.md) |
| `srf_point_cloud/nodes/depth_to_point_cloud_node.hpp` | `DepthToPointCloudNode`: a depth image becomes a cloud — [docs](docs/depth_to_point_cloud.md) |

## Flow

```mermaid
flowchart LR
    A["front camera<br/>PointCloud2"] --> C["point_cloud_merge<br/>same moment · same frame"]
    B["rear camera<br/>PointCloud2"] --> C
    T["tf · tf_static<br/>where each camera is,<br/>how the robot moved"] --> C
    C -->|points| R["reconstruction · ICP · SLAM"]
    C -->|diagnostics| D["rate and misses<br/>of each input"]
```

Parts, threads and one merged cloud from start to end: [architecture](docs/architecture.md). Rules and parameters: [point_cloud_merge](docs/point_cloud_merge.md). Speed and accuracy on real cameras are not measured yet.

## Build

Put srf-engine and srf-tf next to this repo (or pass `-DSRF_ENGINE_DIR=` / `-DSRF_TF_DIR=`; without either they are fetched from GitHub once):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-tf.git
git clone https://github.com/dooboostore-robotics/srf-point-cloud.git && cd srf-point-cloud
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_point_cloud_tests
```

In your project, after srf-engine and srf-tf:

```cmake
add_subdirectory(../srf-point-cloud srf_point_cloud)
target_link_libraries(my_robot PRIVATE srf_point_cloud::srf_point_cloud)
```

## Usage

```cpp
#include "srf_point_cloud/nodes/point_cloud_merge_node.hpp"

nodes.push_back(std::make_unique<srf_point_cloud::PointCloudMergeNode>(
    context, "point_cloud_merge",
    std::map<std::string, srf_engine::ParamValue>{{"input_topics", std::vector<std::string>{"front/depth/color/points", "rear/depth/color/points"}}}));  // → points
```

## License

MIT — see [LICENSE](LICENSE).
