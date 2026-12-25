[English](point_cloud_merge.md) · 한국어

# point_cloud_merge — 점구름 여럿을 하나로

> **요약**: 같은 순간의 점구름을 묶어 TF 로 `output_frame` 에 옮긴 뒤 점구름 하나로 낸다.

Autoware `autoware_pointcloud_preprocessor` 의 `concatenate_data` 와 같은 일이다.

## 동작 원리

1. **묶기**: 점구름은 스탬프가 가장 가깝고 (`timeout_sec` 안) 아직 이 입력이 없는 묶음에 들어가거나, 새 묶음을 연다. 한 카메라의 것이 몰려서 와도 같은 순간의 점구름끼리 만난다.
2. **내기**: 묶음은 스탬프 차례로 나간다. 입력이 다 모였을 때, 빠진 입력이 이미 더 늦은 점구름을 보냈을 때, 또는 묶음을 연 지 `timeout_sec` 이 지났을 때다 (그때까지 온 것만으로). 스탬프가 마지막에 낸 것보다 늦지 않은 점구름은 버린다.
3. **움직임 보정**: `fixed_frame` 이 있으면 점구름마다 제 시각의 제 프레임에서 `fixed_frame` 을 거쳐, 묶음의 가장 늦은 스탬프의 `output_frame` 으로 간다. TF 가 그 시각까지 안 왔으면 묶음은 제한 시간까지 기다린다. 그래도 TF 가 없는 점구름은 뺀다 (하나도 없으면 빈 점구름이 나간다). `fixed_frame` 이 `""` 이면 점구름마다 자기 스탬프의 TF 로만 옮긴다.

## 토픽

| 방향 | 토픽 | 타입 |
|---|---|---|
| 입력 | `input_topics` | `sensor_msgs/PointCloud2` (x, y, z FLOAT32. rgb 는 없어도 된다) |
| 입력 | `tf`, `tf_static` | `tf2_msgs/TFMessage` |
| 출력 | `output_topic` | `sensor_msgs/PointCloud2`: x, y, z, rgb (모든 입력에 있을 때만), 그리고 `vp_x`, `vp_y`, `vp_z` — 그 점을 본 센서의 원점 |
| 출력 | `diagnostics` | 입력마다 상태 하나, `NODE: TOPIC`: 지난 보고 뒤의 `rate_hz`, 그리고 시작부터 센 `clouds`, `misses` (이 입력이 빠진 묶음), `tf_failures`. 지난 보고 뒤로 점구름이 안 왔거나 TF 조회가 한 번이라도 실패했으면 level 1 |

## 파라미터

| 파라미터 | 기본값 | 뜻 |
|---|---|---|
| `input_topics` | (필수) | 합칠 토픽들 (읽기 전용) |
| `output_topic` | `points` | (읽기 전용) |
| `output_frame` | `base_link` | (읽기 전용) |
| `fixed_frame` | `odom` | 움직임을 보정할 프레임. `""` = 안 한다 (읽기 전용) |
| `timeout_sec` | 0.1 | 빠진 입력을 가장 오래 기다리는 시간이자, 한 묶음 안에서 스탬프가 가장 크게 다를 수 있는 폭 |
| `add_viewpoint` | true | `vp_*` 를 더한다 |
| `diagnostics_period` | 1.0 | 초 |
| `enable_points` | true | 합친 점구름을 낸다. `output_topic` 의 이름을 딴 것이고 실행 중에 바꿀 수 있다 |

`timeout_sec`, `add_viewpoint`, `diagnostics_period` 는 실행 중에 바꿀 수 있다. 제한 시간은 10 ms 마다 (그리고 점구름이 올 때) 보므로, 더 짧게 주어도 10 ms 까지만 지켜진다.

## 한계

- 스탬프는 모두 한 시계여야 한다. 시계가 뒤로 가면 (시뮬레이터 초기화, 되풀이되는 녹화) 스탬프가 마지막에 낸 것을 넘을 때까지 점구름을 버린다: 노드를 다시 시작한다.
- 유한하지 않은 점 (NaN) 은 빼므로 출력은 줄 맞춤이 없다 (`height` 1).
- 입력 일부에만 rgb 가 있으면 출력에는 없고, 노드가 한 번 경고한다.
- 아직 안 잰 것: CPU 부하, 늦음, 진짜 카메라들 사이에 남는 어긋남.

## 관련 문서

- [구조](architecture_KO.md) — 부분, 스레드, 흐름

## 소스 위치

- [`include/srf_point_cloud/nodes/point_cloud_merge_node.hpp`](../include/srf_point_cloud/nodes/point_cloud_merge_node.hpp)
- [`src/nodes/point_cloud_merge_node.cpp`](../src/nodes/point_cloud_merge_node.cpp)
