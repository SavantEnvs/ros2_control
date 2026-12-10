// Stand-in for rclcpp/logging.hpp (mayhem layer only). The transmission loaders use it only to
// report a failed load before returning nullptr; this formats the message (so its arguments are
// still evaluated) but drops it, so a fuzzer does not spend its time writing log lines.
#ifndef MAYHEM_SHIM_RCLCPP_LOGGING_HPP_
#define MAYHEM_SHIM_RCLCPP_LOGGING_HPP_
#include <cstdio>
namespace rclcpp
{
struct Logger
{
  const char * name;
};
inline Logger get_logger(const char * name) { return Logger{name}; }
}  // namespace rclcpp
#define RCLCPP_ERROR(logger, ...) \
  do { (void)(logger); char rclcpp_shim_buf_[512]; \
       std::snprintf(rclcpp_shim_buf_, sizeof rclcpp_shim_buf_, __VA_ARGS__); } while (0)
#endif
