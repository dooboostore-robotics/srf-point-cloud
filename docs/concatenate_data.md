# concatenate_data — several point clouds into one

> **Summary**: Clouds of the same moment are grouped, moved into `output_frame` through TF and published as one cloud.

## How it works

1. **Grouping**: a cloud joins the group with the nearest stamp (within `timeout_sec`) that does not have this input yet, or opens a new one. Clouds of one moment meet even when one camera arrives in bursts.
2. **Publishing**: groups go out in stamp order — when every input is there, when a missing input already sent a later cloud, or `timeout_sec` after the group opened (with what arrived). A cloud older than the last published stamp is dropped.
3. **Motion compensation**: with `fixed_frame` each cloud goes from its own frame at its own time, through `fixed_frame`, to `output_frame` at the group's latest stamp. If TF has not reached that time, the group waits until the timeout; a cloud still without TF is left out.

## Topics

| Direction | Topic | Type |
|---|---|---|
| in | `input_topics` | `sensor_msgs/PointCloud2` (x, y, z FLOAT32; optional rgb) |
| in | `tf`, `tf_static` | `tf2_msgs/TFMessage` |
| out | `output_topic` | `sensor_msgs/PointCloud2`: x, y, z, rgb (only if every input has it), and `vp_x`, `vp_y`, `vp_z` — the sensor origin that saw the point |
| out | `diagnostics` | one status per input: rate, missed groups, TF failures |

## Parameters

| Parameter | Default | Meaning |
|---|---|---|
| `input_topics` | (required) | Topics to merge (read-only) |
| `output_topic` | `points` | (read-only) |
| `output_frame` | `base_link` | (read-only) |
| `fixed_frame` | `odom` | Frame for motion compensation; `""` = none (read-only) |
| `timeout_sec` | 0.1 | Longest wait for a missing input, and the largest stamp difference in a group |
| `add_viewpoint` | true | Add `vp_*` |
| `diagnostics_period` | 1.0 | s |

## Source locations

- [`include/srf_point_cloud/nodes/point_cloud_concatenate_node.hpp`](../include/srf_point_cloud/nodes/point_cloud_concatenate_node.hpp)
- [`src/nodes/point_cloud_concatenate_node.cpp`](../src/nodes/point_cloud_concatenate_node.cpp)
