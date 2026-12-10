// Stand-in for rclcpp's build-generated version header (mayhem layer only).
// component_parser.cpp includes it solely to pick urdf/model.hpp (rclcpp >= 29) over the old
// urdf/model.h. The commit image has no ROS 2 install, so this pins the rolling-era answer.
#ifndef MAYHEM_SHIM_RCLCPP_VERSION_H_
#define MAYHEM_SHIM_RCLCPP_VERSION_H_
#define RCLCPP_VERSION_MAJOR (30)
#define RCLCPP_VERSION_MINOR (0)
#define RCLCPP_VERSION_PATCH (0)
#define RCLCPP_VERSION_GTE(major, minor, patch) ( \
    (major < RCLCPP_VERSION_MAJOR) ? true \
    : (major > RCLCPP_VERSION_MAJOR) ? false \
    : (minor < RCLCPP_VERSION_MINOR) ? true \
    : (minor > RCLCPP_VERSION_MINOR) ? false \
    : (patch <= RCLCPP_VERSION_PATCH))
#endif
