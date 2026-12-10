#!/usr/bin/env bash
# mayhem/build.sh — builds the hardware_interface robot-description parser (component_parser.cpp,
# lexical_casts.cpp, with the header-only joint_limits URDF helpers) sanitized, the two libFuzzer
# harnesses + their -standalone reproducers, and the test suite with normal flags.
#
# No ROS 2 install is in the image: the parser's only non-ROS deps (tinyxml2, urdfdom, fmt) come from
# Debian apt, and mayhem/shim/ stands in for the two ROS headers it includes (rclcpp/version.h for a
# version check; urdf/model.hpp, ROS 2's pluginlib wrapper around urdfdom's parseURDF).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
SRC="${SRC:-/mayhem}"
cd "$SRC"

B="$SRC/mayhem/build"
mkdir -p "$B/fuzz" "$B/test"
INC=(-I"$SRC/mayhem/shim" -I"$SRC/hardware_interface/include" -I"$SRC/joint_limits/include"
     -I"$SRC/transmission_interface/include" -I"$SRC/ros2_control_test_assets/include"
     -I/usr/include/urdfdom_headers -I/usr/include/urdfdom
     -I/opt/toolchains/deps/rcpputils-2.13.4/include)
LIBS=(-lurdfdom_model -ltinyxml2 -lfmt)
LIBSRC=(hardware_interface/src/component_parser.cpp hardware_interface/src/lexical_casts.cpp
        transmission_interface/src/simple_transmission_loader.cpp
        transmission_interface/src/differential_transmission_loader.cpp
        transmission_interface/src/four_bar_linkage_transmission_loader.cpp)

# 1) sanitized + instrumented parser objects (the fuzzed code)
FZ=($SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1 -std=c++20)
objs=()
for s in "${LIBSRC[@]}"; do
  o="$B/fuzz/$(basename "${s%.cpp}").o"
  $CXX "${FZ[@]}" "${INC[@]}" -c "$s" -o "$o"
  objs+=("$o")
done
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$B/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/fuzz/standalone_main.o"

# 2) harnesses: libFuzzer binary + standalone reproducer each
for h in parse_urdf_fuzzer lexical_casts_fuzzer transmission_loaders_fuzzer; do
  $CXX "${FZ[@]}" "${INC[@]}" -c "mayhem/harnesses/$h.cpp" -o "$B/fuzz/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/fuzz/$h.o" "${objs[@]}" \
    "$B/fuzz/lsan_off.o" "${LIBS[@]}" -o "$SRC/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/fuzz/$h.o" "${objs[@]}" "$B/fuzz/standalone_main.o" \
    "$B/fuzz/lsan_off.o" "${LIBS[@]}" -o "$SRC/$h-standalone"
done

# 3) test suite, normal flags: upstream's test_lexical_casts.cpp and transmission tests + the parser
#    known-answer tests
T=(-O1 -std=c++20 $COVERAGE_FLAGS)
tobjs=()
for s in "${LIBSRC[@]}"; do
  o="$B/test/$(basename "${s%.cpp}").o"
  $CXX "${T[@]}" "${INC[@]}" -c "$s" -o "$o"
  tobjs+=("$o")
done
$CXX "${T[@]}" "${INC[@]}" hardware_interface/test/test_lexical_casts.cpp \
  hardware_interface/src/lexical_casts.cpp -lgmock_main -lgmock -lgtest -pthread -o "$B/test/test_lexical_casts"
$CXX "${T[@]}" "${INC[@]}" mayhem/oracle/test_parser_oracle.cpp "${tobjs[@]}" "${LIBS[@]}" \
  -lgtest_main -lgtest -pthread -o "$B/test/test_parser_oracle"
# upstream's transmission tests that need no pluginlib (the *_loader_test.cpp ones load via pluginlib)
for t in simple_transmission_test differential_transmission_test four_bar_linkage_transmission_test utils_test; do
  $CXX "${T[@]}" "${INC[@]}" -I"$SRC/transmission_interface/test" "transmission_interface/test/$t.cpp" \
    -lfmt -lgmock_main -lgmock -lgtest -pthread -o "$B/test/$t"
done
echo "build.sh: done"
