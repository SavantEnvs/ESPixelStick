#!/usr/bin/env bash
#
# mayhem/build.sh — host build of ESPixelStick firmware code for fuzzing.
#
# ESPixelStick is ESP8266/ESP32 Arduino firmware built only by PlatformIO for the target chips, so
# there is no host build upstream. This compiles the firmware's own sources for the host as the
# ESP8266 variant (ARDUINO_ARCH_ESP8266), against:
#   - mayhem/shim/        a small host shim of the Arduino/ESP8266 core surface they use
#                         (String, Serial, millis, ESP, the Updater flash writer, LittleFS)
#   - ArduinoJson 7.3.0   the real header-only library, cached in the image (mayhem/Dockerfile)
#   - Time 1.6.1          the real TimeLib, cached in the image (mayhem/Dockerfile)
#   - shim/firmware_stubs.cpp  stand-ins for the output/input/network managers and the FPP
#                         remote-play driver that FileMgr/FPPDiscovery call but that are not under test
# Outputs (in /mayhem):
#   fuzz_efu_process, fuzz_efu_process-standalone   EFU firmware-update parser (src/EFUpdate.cpp)
#   fuzz_file_upload, fuzz_file_upload-standalone   SD upload path (src/FileMgr.cpp handleFileUpload)
#   fuzz_fpp_fseq_meta, fuzz_fpp_fseq_meta-standalone  FSEQ header -> FPP JSON (src/service/FPPDiscovery.cpp)
#   fuzz_ddp_packet, fuzz_ddp_packet-standalone     DDP UDP input driver (src/input/InputDDP.cpp)
#   efu_selftest, upload_selftest, fseq_meta_selftest, ddp_selftest  known-answer tests, normal flags (mayhem/test.sh)
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${ARDUINOJSON_INC:=/opt/toolchains/deps/ArduinoJson-7.3.0/include}"
: "${TIMELIB_SRC:=/opt/toolchains/deps/Time-1.6.1/src}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
[ -f "$ARDUINOJSON_INC/ArduinoJson.h" ] || { echo "missing $ARDUINOJSON_INC/ArduinoJson.h" >&2; exit 1; }
[ -f "$TIMELIB_SRC/TimeLib.h" ] || { echo "missing $TIMELIB_SRC/TimeLib.h" >&2; exit 1; }

# -fms-extensions: FileMgr.hpp declares an enum inside an anonymous struct (accepted by the firmware's
# GCC; clang needs the extension to accept it).
DEFS="-DARDUINO_ARCH_ESP8266 -DARDUINO=10819"
INCS="-I$SRC/mayhem/shim -I$ARDUINOJSON_INC -I$TIMELIB_SRC -I$SRC/include -I$SRC/src"
CXXSTD="-std=gnu++17 -fms-extensions"
SHIM="$SRC/mayhem/shim/shim.cpp"

# Firmware sources each target compiles (instrumented with the fuzz flags + SanCov). TimeLib is the
# real library from deps/, linked uninstrumented (below).
EFU_SRCS="$SRC/src/EFUpdate.cpp"
FILEMGR_SRCS="$SRC/src/FileMgr.cpp $SRC/src/input/InputCommon.cpp $SRC/src/ConstNames.cpp $SRC/src/FastTimer.cpp $SRC/mayhem/shim/firmware_stubs.cpp"
FPP_SRCS="$SRC/src/service/FPPDiscovery.cpp $FILEMGR_SRCS"
DDP_SRCS="$SRC/src/input/InputDDP.cpp $FPP_SRCS"

# C++ harness: build the run-once driver as a C object so its LLVMFuzzerTestOneInput ref keeps C linkage.
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$tmp/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$tmp/lsan_off.o"
# TimeLib is a dependency, not the target: built once, uninstrumented (SPEC §6.2 item 19).
$CXX $CXXSTD $DEFS $INCS -O2 $DEBUG_FLAGS -c "$TIMELIB_SRC/Time.cpp" -o "$tmp/timelib_time.o"
$CXX $CXXSTD $DEFS $INCS -O2 $DEBUG_FLAGS -c "$TIMELIB_SRC/DateStrings.cpp" -o "$tmp/timelib_datestrings.o"
TIMELIB_OBJS="$tmp/timelib_time.o $tmp/timelib_datestrings.o"

build_target() {  # <name> <harness.cpp> <firmware sources...>
    local name="$1" harness="$2"; shift 2
    # One compile line per binary: the fuzz engine flag instruments the firmware sources too.
    $CXX $CXXSTD $DEFS $INCS -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE \
        "$harness" "$@" "$SHIM" "$tmp/lsan_off.o" -o "$SRC/$name"
    $CXX $CXXSTD $DEFS $INCS -O1 $SANITIZER_FLAGS $DEBUG_FLAGS \
        "$harness" "$@" "$SHIM" "$tmp/standalone_main.o" "$tmp/lsan_off.o" -o "$SRC/$name-standalone"
}

build_target fuzz_efu_process "$SRC/mayhem/harnesses/fuzz_efu_process.cpp" $EFU_SRCS
build_target fuzz_file_upload "$SRC/mayhem/harnesses/fuzz_file_upload.cpp" $FILEMGR_SRCS $TIMELIB_OBJS
build_target fuzz_fpp_fseq_meta "$SRC/mayhem/harnesses/fuzz_fpp_fseq_meta.cpp" $FPP_SRCS $TIMELIB_OBJS
build_target fuzz_ddp_packet "$SRC/mayhem/harnesses/fuzz_ddp_packet.cpp" $DDP_SRCS $TIMELIB_OBJS

# Functional oracle: normal flags, no sanitizers (test.sh only runs it).
$CXX $CXXSTD $DEFS $INCS -O2 $COVERAGE_FLAGS \
    "$SRC/mayhem/harnesses/efu_selftest.cpp" $EFU_SRCS "$SHIM" -o "$SRC/efu_selftest"
$CXX $CXXSTD $DEFS $INCS -O2 $COVERAGE_FLAGS \
    "$SRC/mayhem/harnesses/upload_selftest.cpp" $FILEMGR_SRCS $TIMELIB_OBJS "$SHIM" -o "$SRC/upload_selftest"
$CXX $CXXSTD $DEFS $INCS -O2 $COVERAGE_FLAGS \
    "$SRC/mayhem/harnesses/fseq_meta_selftest.cpp" $FPP_SRCS $TIMELIB_OBJS "$SHIM" -o "$SRC/fseq_meta_selftest"
$CXX $CXXSTD $DEFS $INCS -O2 $COVERAGE_FLAGS \
    "$SRC/mayhem/harnesses/ddp_selftest.cpp" $DDP_SRCS $TIMELIB_OBJS "$SHIM" -o "$SRC/ddp_selftest"

echo "build.sh: built fuzz_efu_process{,-standalone} fuzz_file_upload{,-standalone} fuzz_fpp_fseq_meta{,-standalone} fuzz_ddp_packet{,-standalone} efu_selftest upload_selftest fseq_meta_selftest ddp_selftest"
