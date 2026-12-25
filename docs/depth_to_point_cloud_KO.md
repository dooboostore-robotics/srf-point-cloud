[English](depth_to_point_cloud.md) · 한국어

# depth_to_point_cloud — 깊이 영상을 점구름으로

> **요약**: 깊이 영상의 화소마다 카메라의 렌즈 값으로 3D 점 하나를 만든다.

ROS 2 `depth_image_proc` 의 `point_cloud_xyz` 와 같은 일이다. 깊이 화소는 2 바이트, 점은 16 바이트다. 느린 선으로는 깊이 영상을 보내고, 점은 쓰는 쪽에서 만든다.

## 토픽

| 방향 | 토픽 | 타입 |
|---|---|---|
| 받음 | `depth_topic` | `sensor_msgs/Image`: `16UC1` (mm) 이나 `32FC1` (m), 왜곡을 편 것. 0 과 NaN 은 점을 안 낸다 |
| 받음 | `camera_info_topic` | `sensor_msgs/CameraInfo`. `k` 만 쓴다. 렌즈 값을 파라미터로 주면 받지 않는다 |
| 냄 | `output_topic` | `sensor_msgs/PointCloud2`, 영상의 시각 · 프레임 그대로: x, y, z, rgb (회색: 깊이 영상에는 색이 없다) |

## 파라미터

| 파라미터 | 기본값 | 뜻 |
|---|---|---|
| `depth_topic` | `camera/depth/image_rect_raw` | (읽기 전용) |
| `camera_info_topic` | `""` | `""` = `depth_topic` 옆의 `camera_info` (읽기 전용) |
| `output_topic` | `points` | (읽기 전용) |
| `decimation` | 1 | 가로 · 세로 N 칸마다 하나. 실행 중에 바꿀 수 있다 |
| `width`, `height`, `fx`, `fy`, `cx`, `cy` | 0 | `camera_info` 를 안 보내는 카메라의 렌즈 값 (px). 여섯을 다 주거나 다 안 준다 (읽기 전용) |

## 한계

- 렌즈 값이 없거나 다른 크기의 영상 것이면 점구름을 내지 않고 경고한다. 틀린 값은 점을 휘게 한다.
- 점에 색이 없다. 색 영상으로 칠한 점구름은 `realsense-srf` 의 `make_point_cloud` 가 만든다.

## 소스 위치

- [`include/srf_point_cloud/nodes/depth_to_point_cloud_node.hpp`](../include/srf_point_cloud/nodes/depth_to_point_cloud_node.hpp)
- [`src/nodes/depth_to_point_cloud_node.cpp`](../src/nodes/depth_to_point_cloud_node.cpp)
