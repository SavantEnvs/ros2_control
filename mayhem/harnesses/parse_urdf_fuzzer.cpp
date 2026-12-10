// Fuzzes hardware_interface's robot-description parser: the URDF/SDF XML string with its
// <ros2_control> tags, which every controller_manager reads from /robot_description.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include <vector>

#include "hardware_interface/component_parser.hpp"
#include "hardware_interface/hardware_info.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  const std::string urdf(reinterpret_cast<const char *>(data), size);
  try
  {
    auto infos = hardware_interface::parse_control_resources_from_urdf(urdf);
    for (const auto & hi : infos)
    {
      // what ResourceManager / the hardware components do with the parsed info next
      hardware_interface::parse_state_interface_descriptions(hi.joints);
      hardware_interface::parse_command_interface_descriptions(hi.joints);
      hardware_interface::parse_state_interface_descriptions(hi.sensors);
      hardware_interface::parse_state_interface_descriptions(hi.gpios);
      hardware_interface::parse_command_interface_descriptions(hi.gpios);
    }
  }
  catch (const std::exception &)
  {
    // the parser reports malformed descriptions by throwing (its documented contract)
  }
  return 0;
}
