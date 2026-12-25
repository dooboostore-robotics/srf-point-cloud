[English](architecture.md) · 한국어

# 구조

> **요약**: 여기는 `point_cloud_merge` 의 설명이다 ([depth_to_point_cloud](depth_to_point_cloud_KO.md) 은 렌즈 값 말고는 상태가 없는 따로 도는 노드다). `sensor_msgs/PointCloud2` 토픽 여럿과 TF 를 읽어 점구름 하나를 낸다. 파라미터와 토픽은 [point_cloud_merge](point_cloud_merge_KO.md) 에 있다.

## 부분

```mermaid
flowchart LR
    A["앞 점구름"] --> G
    B["뒤 점구름"] --> G
    subgraph N["point_cloud_merge"]
        G["스탬프로 묶기"] --> R["다 됐나?<br/>모두 왔거나 제한 시간"]
        R --> M["output_frame 으로<br/>합치기"]
        TF["TF 버퍼"] --> M
    end
    T["tf · tf_static"] --> TF
    M --> O["points"]
    N --> D["diagnostics"]
```

| 부분 | 코드 | 하는 일 |
|---|---|---|
| 묶기 | `on_cloud`, `Collector` | 점구름마다 스탬프가 가장 가까운 묶음에 넣고, 묶음을 스탬프 차례로 둔다 |
| 다 됐나 | `publish_ready` | 가장 오래된 묶음을 보낸다: 입력이 다 모였을 때, 빠진 입력이 이미 더 늦은 점구름을 보냈을 때, 또는 제한 시간이 됐을 때 |
| 합치기 | `merge`, `pack` | 점구름마다 묶음의 가장 늦은 스탬프의 `output_frame` 으로 옮기고, NaN 점을 빼고, `rgb` 와 `vp_*` 를 더한다 |
| TF | `srf_tf::Buffer`, `TransformListener` | 지난 10 초의 TF 이력 |
| 진단 | `publish_diagnostics` | 입력마다의 속도, 빠진 횟수, TF 실패 |

## 스레드

이 노드는 스레드를 만들지 않는다. 점구름, 10 ms 타이머, 진단 타이머가 srf-engine 의 executor 위, 노드의 strand 에서 하나씩 차례로 돈다. TF 콜백은 reentrant 다: 다른 워커에서 같은 때 돌 수 있고, TF 버퍼는 자기 잠금이 있다. 입력과 묶음은 mutex 하나가 지킨다. 합친 점구름은 그 mutex 를 놓은 뒤에 낸다.

## 흐름

합친 점구름 하나와, 무엇이 빠졌을 때:

```mermaid
sequenceDiagram
    participant A as 앞 카메라
    participant B as 뒤 카메라
    participant C as point_cloud_merge
    participant T as TF 버퍼
    participant S as points
    A->>C: t 의 점구름
    Note over C: 묶음을 열고 뒤 카메라를 기다린다
    B->>C: t + 20 ms 의 점구름
    C->>T: 점구름마다 제 시각의 프레임<br/>→ t + 20 ms 의 output_frame
    alt TF 가 있음
        C->>S: 합친 점구름, 스탬프 t + 20 ms
    else TF 가 아직 거기까지 안 옴
        Note over C: 제한 시간까지 10 ms 마다 다시 해 본다
        C->>S: TF 가 있는 점구름만 (나머지는 tf_failures + 1)
    end
    A->>C: 다음 점구름
    alt 뒤 카메라가 timeout_sec 동안 안 보냄
        C->>S: 앞 점구름만 (뒤는 misses + 1)
    end
    B->>C: 마지막에 낸 스탬프보다 늦지 않은 점구름
    Note over C: 버린다
```

## 메시지

이 저장소는 메시지를 정의하지 않는다. [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 의 `sensor_msgs/PointCloud2`, `tf2_msgs/TFMessage`, `diagnostic_msgs/DiagnosticArray` (`srf_engine/msgs.hpp`) 를 쓰고, 필드는 ROS 2 메시지와 같다. 출력의 `vp_x`, `vp_y`, `vp_z` 필드는 `srf_engine::read_viewpoints` (`srf_engine/cloud_io.hpp`) 로 읽는다.
