English · [한국어](README_KO.md)

# srf-point-cloud — point cloud nodes

> **Summary**: **concatenate_data** merges the point clouds of several sensors into one cloud, in one frame and at one time, so that the nodes after it (reconstruction, ICP, SLAM) read a single topic. Same role as `concatenate_data` in Autoware's `autoware_pointcloud_preprocessor`.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): one static library, `srf_point_cloud` (CMake target `srf_point_cloud::srf_point_cloud`), built on [srf-engine](https://github.com/dooboostore-robotics/srf-engine) and [srf-tf](https://github.com/dooboostore-robotics/srf-tf). Moved out of [srf-point-cloud-reconstruction](https://github.com/dooboostore-robotics/srf-point-cloud-reconstruction); the node name, topics and parameters are unchanged.

| Header | Contents |
|---|---|
| `srf_point_cloud/nodes/point_cloud_concatenate_node.hpp` | `PointCloudConcatenateNode` — [docs](docs/concatenate_data.md) |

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
#include "srf_point_cloud/nodes/point_cloud_concatenate_node.hpp"

nodes.push_back(std::make_unique<srf_point_cloud::PointCloudConcatenateNode>(
    context, "concatenate_data",
    std::map<std::string, srf_engine::ParamValue>{{"input_topics", std::vector<std::string>{"front/depth/color/points", "rear/depth/color/points"}}}));  // → points
```

## License

MIT — see [LICENSE](LICENSE).
