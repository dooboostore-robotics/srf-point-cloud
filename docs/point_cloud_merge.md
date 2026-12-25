English · [한국어](point_cloud_merge_KO.md)

# point_cloud_merge — several point clouds into one

> **Summary**: Clouds of the same moment are grouped, moved into `output_frame` through TF and published as one cloud.

The same job as `concatenate_data` in Autoware's `autoware_pointcloud_preprocessor`.

## How it works

1. **Grouping**: a cloud joins the group with the nearest stamp (within `timeout_sec`) that does not have this input yet, or opens a new one. Clouds of one moment meet even when one camera arrives in bursts.
2. **Publishing**: groups go out in stamp order — when every input is there, when a missing input already sent a later cloud, or `timeout_sec` after the group opened (with what arrived). A cloud whose stamp is not later than the last published one is dropped.
3. **Motion compensation**: with `fixed_frame` each cloud goes from its own frame at its own time, through `fixed_frame`, to `output_frame` at the group's latest stamp. If TF has not reached that time, the group waits until the timeout; a cloud still without TF is left out (an empty cloud goes out if none has TF). With `fixed_frame` `""` each cloud is moved with the TF of its own stamp only.

## Topics

| Direction | Topic | Type |
|---|---|---|
| in | `input_topics` | `sensor_msgs/PointCloud2` (x, y, z FLOAT32; optional rgb) |
| in | `tf`, `tf_static` | `tf2_msgs/TFMessage` |
| out | `output_topic` | `sensor_msgs/PointCloud2`: x, y, z, rgb (only if every input has it), and `vp_x`, `vp_y`, `vp_z` — the sensor origin that saw the point |
| out | `diagnostics` | one status per input, `NODE: TOPIC`: `rate_hz` since the last report, and since the start `clouds`, `misses` (groups without this input), `tf_failures`. Level 1 when no cloud came since the last report, or once a TF lookup has failed |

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
| `enable_points` | true | Publish the merged cloud. Named after `output_topic`; changeable at run time |

`timeout_sec`, `add_viewpoint` and `diagnostics_period` can be changed at run time. The timeout is looked at every 10 ms (and when a cloud arrives), so a smaller one is kept only to 10 ms.

## Limits

- The stamps must share one clock. After the clock has gone back (simulator reset, a looped recording), clouds are dropped until their stamps pass the last published one: restart the node.
- Non-finite points (NaN) are left out, so the output is unorganized (`height` 1).
- If only some inputs have rgb, the output has none and the node warns once.
- Not measured yet: CPU load, latency and the misalignment that remains between real cameras.

## Related docs

- [Architecture](architecture.md) — parts, threads and flow

## Source locations

- [`include/srf_point_cloud/nodes/point_cloud_merge_node.hpp`](../include/srf_point_cloud/nodes/point_cloud_merge_node.hpp)
- [`src/nodes/point_cloud_merge_node.cpp`](../src/nodes/point_cloud_merge_node.cpp)
