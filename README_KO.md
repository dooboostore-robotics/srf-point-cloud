[English](README.md) · 한국어

# srf-point-cloud — 점구름 노드

> **요약**: **concatenate_data** 는 여러 센서의 점구름을 한 프레임 · 한 시각의 구름 하나로 합친다. 뒤의 노드 (재구성 · ICP · SLAM) 는 토픽 하나만 본다. Autoware `autoware_pointcloud_preprocessor` 의 `concatenate_data` 와 같은 자리다.

[srf 가족](https://github.com/dooboostore-robotics/srf#the-srf-family) 의 하나: 정적 라이브러리 `srf_point_cloud` (CMake 타깃 `srf_point_cloud::srf_point_cloud`) 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 과 [srf-tf](https://github.com/dooboostore-robotics/srf-tf) 위에 선다. [srf-point-cloud-reconstruction](https://github.com/dooboostore-robotics/srf-point-cloud-reconstruction) 에서 옮겨 왔다. 노드 이름 · 토픽 · 파라미터는 그대로다.

| 헤더 | 내용 |
|---|---|
| `srf_point_cloud/nodes/point_cloud_concatenate_node.hpp` | `PointCloudConcatenateNode` — [문서](docs/concatenate_data.md) |

## 빌드

srf-engine 과 srf-tf 를 이 저장소 옆에 둔다 (또는 `-DSRF_ENGINE_DIR=` / `-DSRF_TF_DIR=`; 둘 다 없으면 GitHub 에서 한 번 받는다):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-tf.git
git clone https://github.com/dooboostore-robotics/srf-point-cloud.git && cd srf-point-cloud
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_point_cloud_tests
```

쓰는 프로젝트에서는 srf-engine · srf-tf 뒤에:

```cmake
add_subdirectory(../srf-point-cloud srf_point_cloud)
target_link_libraries(my_robot PRIVATE srf_point_cloud::srf_point_cloud)
```

## 쓰기

```cpp
#include "srf_point_cloud/nodes/point_cloud_concatenate_node.hpp"

nodes.push_back(std::make_unique<srf_point_cloud::PointCloudConcatenateNode>(
    context, "concatenate_data",
    std::map<std::string, srf_engine::ParamValue>{{"input_topics", std::vector<std::string>{"front/depth/color/points", "rear/depth/color/points"}}}));  // → points
```

## 라이선스

MIT — [LICENSE](LICENSE).
