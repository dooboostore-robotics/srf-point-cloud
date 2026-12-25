English · [한국어](architecture_KO.md)

# Architecture

> **Summary**: This page is about `point_cloud_merge` ([depth_to_point_cloud](depth_to_point_cloud.md) is a separate node with no state but the lens). It reads several `sensor_msgs/PointCloud2` topics and TF, and publishes one cloud. Parameters and topics are in [point_cloud_merge](point_cloud_merge.md).

## Parts

```mermaid
flowchart LR
    A["front cloud"] --> G
    B["rear cloud"] --> G
    subgraph N["point_cloud_merge"]
        G["group by stamp"] --> R["ready?<br/>all here, or timeout"]
        R --> M["merge into<br/>output_frame"]
        TF["TF buffer"] --> M
    end
    T["tf · tf_static"] --> TF
    M --> O["points"]
    N --> D["diagnostics"]
```

| Part | Code | What it does |
|---|---|---|
| group | `on_cloud`, `Collector` | Puts each cloud into the group with the nearest stamp, keeps the groups in stamp order |
| ready | `publish_ready` | Sends the oldest group when every input is there, when a missing input already sent a later cloud, or at the timeout |
| merge | `merge`, `pack` | Moves each cloud to `output_frame` at the latest stamp of the group, drops NaN points, adds `rgb` and `vp_*` |
| TF | `srf_tf::Buffer`, `TransformListener` | The TF history of the last 10 s |
| diagnostics | `publish_diagnostics` | Rate, misses and TF failures of each input |

## Threads

The node starts no thread. The clouds, the 10 ms timer and the diagnostics timer run one after another on the node's strand, on the executor of srf-engine. TF callbacks are reentrant: they may run at the same time on another worker, and the TF buffer has its own lock. One mutex guards the inputs and the groups. The merged cloud is published after that mutex is released.

## Flow

One merged cloud, and what happens when something is missing:

```mermaid
sequenceDiagram
    participant A as front camera
    participant B as rear camera
    participant C as point_cloud_merge
    participant T as TF buffer
    participant S as points
    A->>C: cloud at t
    Note over C: opens a group, waits for the rear camera
    B->>C: cloud at t + 20 ms
    C->>T: each cloud's frame at its own time<br/>→ output_frame at t + 20 ms
    alt TF is there
        C->>S: merged cloud, stamp t + 20 ms
    else TF has not come that far yet
        Note over C: tries again every 10 ms until the timeout
        C->>S: the clouds that have TF (tf_failures + 1 for the others)
    end
    A->>C: next cloud
    alt the rear camera sends nothing for timeout_sec
        C->>S: the front cloud alone (misses + 1 for the rear)
    end
    B->>C: a cloud not later than the last published stamp
    Note over C: dropped
```

## Messages

This repository defines no message. It uses `sensor_msgs/PointCloud2`, `tf2_msgs/TFMessage` and `diagnostic_msgs/DiagnosticArray` of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf_engine/msgs.hpp`), which have the fields of the ROS 2 messages. The `vp_x`, `vp_y`, `vp_z` fields of the output are read back with `srf_engine::read_viewpoints` (`srf_engine/cloud_io.hpp`).
