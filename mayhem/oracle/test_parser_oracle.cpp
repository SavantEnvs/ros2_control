// Known-answer tests for hardware_interface::parse_control_resources_from_urdf (mayhem layer).
// Upstream's test_component_parser.cpp needs rclcpp/pal_statistics (via handle.hpp), which the
// commit image does not carry; these assert the same parser on fixed descriptions.
#include <stdexcept>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "hardware_interface/component_parser.hpp"

using hardware_interface::parse_control_resources_from_urdf;

namespace
{
const std::string kUrdf = R"(<?xml version="1.0"?>
<robot name="rrbot">
  <link name="world"/>
  <link name="l1"/>
  <link name="l2"/>
  <joint name="joint1" type="revolute">
    <parent link="world"/><child link="l1"/>
    <limit lower="-1.5" upper="1.5" effort="10" velocity="2.5"/>
  </joint>
  <joint name="joint2" type="revolute">
    <parent link="l1"/><child link="l2"/>
    <limit lower="-3" upper="3" effort="5" velocity="1"/>
    <mimic joint="joint1" multiplier="2" offset="0.5"/>
  </joint>
  <ros2_control name="RRBotSystem" type="system">
    <hardware>
      <plugin>mock_components/GenericSystem</plugin>
      <param name="example_param_write_for_sec">2.5</param>
    </hardware>
    <joint name="joint1">
      <command_interface name="position">
        <param name="min">-1</param>
        <param name="max">1</param>
      </command_interface>
      <state_interface name="position">
        <param name="initial_value">0.25</param>
      </state_interface>
      <state_interface name="velocity"/>
    </joint>
    <joint name="joint2">
      <state_interface name="position"/>
    </joint>
    <sensor name="tcp_fts">
      <state_interface name="force.x"/>
      <state_interface name="torque.z"/>
      <param name="frame_id">l2</param>
    </sensor>
    <transmission name="t1">
      <plugin>transmission_interface/SimpleTransmission</plugin>
      <joint name="joint1" role="joint1">
        <mechanical_reduction>325.949</mechanical_reduction>
      </joint>
      <actuator name="act1" role="actuator1"/>
    </transmission>
  </ros2_control>
</robot>
)";
}  // namespace

TEST(ParserOracle, SystemBasics)
{
  auto infos = parse_control_resources_from_urdf(kUrdf);
  ASSERT_EQ(infos.size(), 1u);
  const auto & hi = infos[0];
  EXPECT_EQ(hi.name, "RRBotSystem");
  EXPECT_EQ(hi.type, "system");
  EXPECT_EQ(hi.hardware_plugin_name, "mock_components/GenericSystem");
  EXPECT_EQ(hi.hardware_parameters.at("example_param_write_for_sec"), "2.5");
}

TEST(ParserOracle, JointsAndInterfaces)
{
  const auto hi = parse_control_resources_from_urdf(kUrdf).at(0);
  ASSERT_EQ(hi.joints.size(), 2u);
  EXPECT_EQ(hi.joints[0].name, "joint1");
  ASSERT_EQ(hi.joints[0].command_interfaces.size(), 1u);
  EXPECT_EQ(hi.joints[0].command_interfaces[0].name, "position");
  EXPECT_EQ(hi.joints[0].command_interfaces[0].min, "-1");
  EXPECT_EQ(hi.joints[0].command_interfaces[0].max, "1");
  ASSERT_EQ(hi.joints[0].state_interfaces.size(), 2u);
  EXPECT_EQ(hi.joints[0].state_interfaces[0].initial_value, "0.25");
  EXPECT_EQ(hi.joints[0].state_interfaces[1].name, "velocity");
  ASSERT_EQ(hi.sensors.size(), 1u);
  EXPECT_EQ(hi.sensors[0].name, "tcp_fts");
  EXPECT_EQ(hi.sensors[0].parameters.at("frame_id"), "l2");
}

TEST(ParserOracle, InterfaceDescriptions)
{
  const auto hi = parse_control_resources_from_urdf(kUrdf).at(0);
  auto st = hardware_interface::parse_state_interface_descriptions(hi.joints);
  ASSERT_EQ(st.size(), 3u);
  EXPECT_EQ(st[0].get_name(), "joint1/position");
  EXPECT_EQ(st[1].get_name(), "joint1/velocity");
  EXPECT_EQ(st[2].get_name(), "joint2/position");
  auto cmd = hardware_interface::parse_command_interface_descriptions(hi.joints);
  ASSERT_EQ(cmd.size(), 1u);
  EXPECT_EQ(cmd[0].get_name(), "joint1/position");
  auto ss = hardware_interface::parse_state_interface_descriptions(hi.sensors);
  ASSERT_EQ(ss.size(), 2u);
  EXPECT_EQ(ss[1].get_name(), "tcp_fts/torque.z");
}

TEST(ParserOracle, LimitsFromUrdf)
{
  const auto hi = parse_control_resources_from_urdf(kUrdf).at(0);
  ASSERT_TRUE(hi.limits.count("joint1"));
  const auto & lim = hi.limits.at("joint1");
  EXPECT_TRUE(lim.has_position_limits);
  // the <command_interface> min/max (-1, 1) tighten the URDF's (-1.5, 1.5)
  EXPECT_DOUBLE_EQ(lim.min_position, -1.0);
  EXPECT_DOUBLE_EQ(lim.max_position, 1.0);
  EXPECT_DOUBLE_EQ(lim.max_velocity, 2.5);
}

TEST(ParserOracle, MimicAndTransmission)
{
  const auto hi = parse_control_resources_from_urdf(kUrdf).at(0);
  ASSERT_EQ(hi.mimic_joints.size(), 1u);
  EXPECT_EQ(hi.mimic_joints[0].joint_index, 1u);
  EXPECT_EQ(hi.mimic_joints[0].mimicked_joint_index, 0u);
  EXPECT_DOUBLE_EQ(hi.mimic_joints[0].multiplier, 2.0);
  EXPECT_DOUBLE_EQ(hi.mimic_joints[0].offset, 0.5);
  ASSERT_EQ(hi.transmissions.size(), 1u);
  EXPECT_EQ(hi.transmissions[0].type, "transmission_interface/SimpleTransmission");
  ASSERT_EQ(hi.transmissions[0].joints.size(), 1u);
  EXPECT_DOUBLE_EQ(hi.transmissions[0].joints[0].mechanical_reduction, 325.949);
  EXPECT_EQ(hi.transmissions[0].actuators.at(0).name, "act1");
}

TEST(ParserOracle, RejectsBadDescriptions)
{
  EXPECT_THROW(parse_control_resources_from_urdf(""), std::runtime_error);
  EXPECT_THROW(parse_control_resources_from_urdf("<robot name=\"r\"><link name=\"l\"/></robot>"),
               std::runtime_error);
  EXPECT_THROW(parse_control_resources_from_urdf("<robot"), std::runtime_error);
  // joint in <ros2_control> but not in the kinematic URDF
  EXPECT_THROW(parse_control_resources_from_urdf(
    "<robot name=\"r\"><link name=\"l\"/><ros2_control name=\"s\" type=\"system\"><hardware>"
    "<plugin>p</plugin></hardware><joint name=\"nope\"><state_interface name=\"position\"/>"
    "</joint></ros2_control></robot>"), std::runtime_error);
}
