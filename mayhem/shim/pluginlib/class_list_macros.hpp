// Stand-in for pluginlib/class_list_macros.hpp (mayhem layer only). The harness calls the loader
// classes directly, so the plugin registration is not needed.
#ifndef MAYHEM_SHIM_PLUGINLIB_CLASS_LIST_MACROS_HPP_
#define MAYHEM_SHIM_PLUGINLIB_CLASS_LIST_MACROS_HPP_
#define PLUGINLIB_EXPORT_CLASS(class_type, base_class_type)
#endif
