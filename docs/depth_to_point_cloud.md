English · [한국어](depth_to_point_cloud_KO.md)

# depth_to_point_cloud — depth image to point cloud

> **Summary**: Every pixel of a depth image becomes a 3D point, using the lens values of the camera.

The same job as `point_cloud_xyz` in ROS 2's `depth_image_proc`. A depth pixel is 2 bytes and a point is 16, so on a slow link send the depth image and make the points where they are used.

## Topics

| Direction | Topic | Type |
|---|---|---|
| in | `depth_topic` | `sensor_msgs/Image`: `16UC1` (mm) or `32FC1` (m), already undistorted. 0 and NaN give no point |
| in | `camera_info_topic` | `sensor_msgs/CameraInfo`; only `k` is used. Not subscribed when the lens is given as parameters |
| out | `output_topic` | `sensor_msgs/PointCloud2` with the stamp and frame of the image: x, y, z, rgb (gray: a depth image has no color) |

## Parameters

| Parameter | Default | Meaning |
|---|---|---|
| `depth_topic` | `camera/depth/image_rect_raw` | (read-only) |
| `camera_info_topic` | `""` | `""` = `camera_info` next to `depth_topic` (read-only) |
| `output_topic` | `points` | (read-only) |
| `decimation` | 1 | Every Nth row and column; changeable at run time |
| `width`, `height`, `fx`, `fy`, `cx`, `cy` | 0 | The lens (px) of a camera that sends no `camera_info`. Give all six or none (read-only) |

## Limits

- Without lens values, or when they are for another image size, no cloud is published and the node warns: wrong values would bend the points.
- The points have no color. For a cloud colored by a color image, `realsense-srf` has `make_point_cloud`.

## Source locations

- [`include/srf_point_cloud/nodes/depth_to_point_cloud_node.hpp`](../include/srf_point_cloud/nodes/depth_to_point_cloud_node.hpp)
- [`src/nodes/depth_to_point_cloud_node.cpp`](../src/nodes/depth_to_point_cloud_node.cpp)
