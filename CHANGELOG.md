# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Added

- `PointCloudMergeNode` (`point_cloud_merge`; before the move `PointCloudConcatenateNode`, `concatenate_data`), moved out of [srf-point-cloud-reconstruction](https://github.com/dooboostore-robotics/srf-point-cloud-reconstruction) with its tests (was `srf_point_cloud_reconstruction::`, header `srf_point_cloud_reconstruction/nodes/`; now `srf_point_cloud::`, header `srf_point_cloud/nodes/`). Topics, parameters and behaviour are unchanged.
