// Fuzzes hardware_interface's string casts (lexical_casts.hpp), which turn <param>/<limits>/
// initial_value text from the robot description into numbers, bools and arrays.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include <vector>

#include "hardware_interface/lexical_casts.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
  const std::string s(reinterpret_cast<const char *>(data), size);
  namespace hi = hardware_interface;
#define TRY(expr) try { (void)(expr); } catch (const std::exception &) {}
  TRY(hi::stod(s));
  TRY(hi::stof(s));
  TRY(hi::stoi8(s));
  TRY(hi::stoi16(s));
  TRY(hi::stoi32(s));
  TRY(hi::stoi64(s));
  TRY(hi::stoui8(s));
  TRY(hi::stoui16(s));
  TRY(hi::stoui32(s));
  TRY(hi::stoui64(s));
  TRY(hi::to_lower_case(s));
  TRY(hi::parse_bool(s));
  TRY(hi::parse_string_array(s));
  TRY(hi::parse_array<double>(s));
  TRY(hi::parse_array<bool>(s));
  TRY(hi::parse_array<std::string>(s));
#undef TRY
  return 0;
}
