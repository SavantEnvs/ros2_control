// Fuzzes the transmission loaders (Simple, Differential, FourBarLinkage) on the <transmission>
// blocks of a robot description, then drives each loaded transmission once in both directions,
// as ResourceManager-side transmission users do.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "hardware_interface/component_parser.hpp"
#include "transmission_interface/differential_transmission_loader.hpp"
#include "transmission_interface/four_bar_linkage_transmission_loader.hpp"
#include "transmission_interface/simple_transmission_loader.hpp"
#include "transmission_interface/transmission.hpp"

using transmission_interface::ActuatorHandle;
using transmission_interface::JointHandle;

static void drive(transmission_interface::Transmission & t, const uint8_t * data, size_t size)
{
  const char * kIfaces[] = {"position", "velocity", "effort"};
  const size_t nj = t.num_joints(), na = t.num_actuators();
  if (nj > 16 || na > 16) return;
  std::vector<double> jv(nj * 3), av(na * 3);
  for (size_t i = 0; i < av.size(); ++i) av[i] = size ? static_cast<int8_t>(data[i % size]) : 1.0;
  std::vector<JointHandle> jh;
  std::vector<ActuatorHandle> ah;
  for (size_t i = 0; i < nj; ++i)
    for (int k = 0; k < 3; ++k) jh.emplace_back("j" + std::to_string(i), kIfaces[k], &jv[i * 3 + k]);
  for (size_t i = 0; i < na; ++i)
    for (int k = 0; k < 3; ++k) ah.emplace_back("a" + std::to_string(i), kIfaces[k], &av[i * 3 + k]);
  t.configure(jh, ah);
  t.actuator_to_joint();
  t.joint_to_actuator();
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  const std::string urdf(reinterpret_cast<const char *>(data), size);
  std::vector<hardware_interface::HardwareInfo> infos;
  try
  {
    infos = hardware_interface::parse_control_resources_from_urdf(urdf);
  }
  catch (const std::exception &)
  {
    return 0;  // the parser's documented way of rejecting a description
  }
  transmission_interface::SimpleTransmissionLoader simple;
  transmission_interface::DifferentialTransmissionLoader diff;
  transmission_interface::FourBarLinkageTransmissionLoader fourbar;
  transmission_interface::TransmissionLoader * loaders[] = {&simple, &diff, &fourbar};
  for (const auto & hi : infos)
  {
    for (const auto & ti : hi.transmissions)
    {
      for (auto * loader : loaders)
      {
        std::shared_ptr<transmission_interface::Transmission> t = loader->load(ti);
        if (!t) continue;
        try
        {
          drive(*t, data, size);
        }
        catch (const std::exception &)
        {
          // configure() throws transmission_interface::Exception on mismatched handles
        }
      }
    }
  }
  return 0;
}
