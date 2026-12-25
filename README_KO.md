[English](README.md) · 한국어

# srf-point-cloud — 점구름 노드

**카메라 네 대가, 한 장면으로.** 카메라 여럿의 점을 좌표 하나, 순간 하나로 맞춰 점구름 하나로 만든다. [소개 페이지](https://dooboostore-robotics.github.io/package/srf-point-cloud).

![카메라 네 대의 점이 따로 있다가 하나로 합쳐진다](docs/images/front/hero.gif)

*시뮬레이션 로봇의 깊이 카메라 네 대. 합치기 전과 뒤.*

| 읽을 토픽은 하나 | 움직이는 중에도 같은 순간 | 점은 그대로 |
|---|---|---|
| 지도 만들기와 SLAM은 `points`만 읽는다. 카메라가 몇 대인지 몰라도 된다. | 조금씩 다른 때 찍은 것을 TF로 같은 시각에 맞춘다. | 점을 모을 뿐 평균 내지 않는다. 어느 카메라가 본 점인지도 남길 수 있다. |

## 해 보기: 앞과 뒤

앞 카메라에서 점 둘, 뒤 카메라에서 점 하나가 온다:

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

여기서는 점을 지어냈다. 진짜 카메라로 속도와 정확도는 아직 재지 않았다. [빌드](#빌드)대로 빌드한다.

## 무엇이 들어 있나

> **요약**: 여러 센서의 점구름을 받아 새 점구름 하나를 만든다. **point_cloud_merge** 가 한 프레임 · 한 시각으로 모아 주므로, 뒤의 노드 (재구성 · ICP · SLAM) 는 토픽 하나만 본다. 점은 평균 내지 않고 모으기만 한다. IMU 는 [srf-imu](https://github.com/dooboostore-robotics/srf-imu/blob/main/README_KO.md) 가 같은 일을 하고, 거기서는 무게 평균을 낸다.

[srf 가족](https://github.com/dooboostore-robotics/srf/blob/main/README_KO.md#srf-패밀리) 의 하나: 정적 라이브러리 `srf_point_cloud` (CMake 타깃 `srf_point_cloud::srf_point_cloud`) 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 과 [srf-tf](https://github.com/dooboostore-robotics/srf-tf) 위에 선다. [srf-point-cloud-reconstruction](https://github.com/dooboostore-robotics/srf-point-cloud-reconstruction) 에서 옮겨 왔다. 토픽 · 파라미터는 그대로다.

| 헤더 | 내용 |
|---|---|
| `srf_point_cloud/nodes/point_cloud_merge_node.hpp` | `PointCloudMergeNode` — [문서](docs/point_cloud_merge_KO.md) |
| `srf_point_cloud/nodes/depth_to_point_cloud_node.hpp` | `DepthToPointCloudNode`: 깊이 영상을 점구름으로 — [문서](docs/depth_to_point_cloud_KO.md) |

## 흐름

```mermaid
flowchart LR
    A["앞 카메라<br/>PointCloud2"] --> C["point_cloud_merge<br/>같은 순간<br/>같은 프레임"]
    B["뒤 카메라<br/>PointCloud2"] --> C
    T["tf · tf_static<br/>카메라 자리,<br/>로봇의 움직임"] --> C
    C -->|points| R["재구성<br/>ICP · SLAM"]
    C -->|diagnostics| D["입력마다<br/>빈도 · 빠짐"]
```

짜임 · 스레드 · 구름 하나가 합쳐지는 차례: [architecture](docs/architecture_KO.md). 규칙과 파라미터: [point_cloud_merge](docs/point_cloud_merge_KO.md). 진짜 카메라에서의 빠르기 · 정확도는 아직 재지 않았다.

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
#include "srf_point_cloud/nodes/point_cloud_merge_node.hpp"

nodes.push_back(std::make_unique<srf_point_cloud::PointCloudMergeNode>(
    context, "point_cloud_merge",
    std::map<std::string, srf_engine::ParamValue>{{"input_topics", std::vector<std::string>{"front/depth/color/points", "rear/depth/color/points"}}}));  // → points
```

## 라이선스

MIT — [LICENSE](LICENSE).
