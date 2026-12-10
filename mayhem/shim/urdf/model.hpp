// Stand-in for ROS 2's urdf::Model (package `urdf`, mayhem layer only).
// ROS 2's Model::initString picks a parser plugin via pluginlib; for a URDF document that is the
// urdfdom plugin, which calls urdf::parseURDF. The commit image has no ROS 2 (pluginlib,
// class_loader, ament_index) install, so this calls Debian's urdfdom parseURDF directly: the same
// parser and the same resulting ModelInterface that component_parser.cpp then reads.
#ifndef MAYHEM_SHIM_URDF_MODEL_HPP_
#define MAYHEM_SHIM_URDF_MODEL_HPP_
#include <string>
#include "urdf_model/model.h"
#include "urdf_parser/urdf_parser.h"
namespace urdf
{
class Model : public ModelInterface
{
public:
  bool initString(const std::string & xml)
  {
    ModelInterfaceSharedPtr parsed = urdf::parseURDF(xml);
    if (!parsed) return false;
    static_cast<ModelInterface &>(*this) = *parsed;
    return true;
  }
};
}  // namespace urdf
#endif
