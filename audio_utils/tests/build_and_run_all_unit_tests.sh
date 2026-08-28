#!/bin/bash
#
# Run tests in this directory.
#

if [ -z "$ANDROID_BUILD_TOP" ]; then
    echo "Android build environment not set"
    exit -1
fi

# ensure we have mm
. $ANDROID_BUILD_TOP/build/envsetup.sh

mm

echo "waiting for device"

adb root && adb wait-for-device remount

echo "========================================"

NATIVETEST_DIR="data/nativetest"
if [ -d "$OUT/data/nativetest64" ]; then
    NATIVETEST_DIR="data/nativetest64"
fi

LIB_DIR="system/lib"
if [ -d "$OUT/system/lib64" ]; then
    LIB_DIR="system/lib64"
fi

BENCHMARK_DIR="data/benchmarktest"
if [ -d "$OUT/data/benchmarktest64" ]; then
    BENCHMARK_DIR="data/benchmarktest64"
fi

echo "testing audio_fdtostring"
adb push $OUT/$NATIVETEST_DIR/audio_fdtostring_tests/audio_fdtostring_tests /system/bin
adb shell /system/bin/audio_fdtostring_tests

echo "testing audio_primitives"
adb push $OUT/$LIB_DIR/libaudioutils.so /$LIB_DIR
adb push $OUT/$NATIVETEST_DIR/audio_primitives_tests/audio_primitives_tests /system/bin
adb shell /system/bin/audio_primitives_tests

echo "testing audio_power"
adb push $OUT/$NATIVETEST_DIR/audio_power_tests/audio_power_tests /system/bin
adb shell /system/bin/audio_power_tests

echo "testing audio_channels"
adb push $OUT/$NATIVETEST_DIR/audio_channels_tests/audio_channels_tests /system/bin
adb shell /system/bin/audio_channels_tests

echo "audio_string test"
adb push $OUT/$NATIVETEST_DIR/audio_string_tests/audio_string_tests /system/bin
adb shell /system/bin/audio_string_tests

echo "audio_format tests"
adb push $OUT/$NATIVETEST_DIR/audio_format_tests/audio_format_tests /system/bin
adb shell /system/bin/audio_format_tests

echo "audio_simplelog tests"
adb push $OUT/$NATIVETEST_DIR/audio_simplelog_tests/audio_simplelog_tests /system/bin
adb shell /system/bin/audio_simplelog_tests

echo "audio_statistics tests"
adb push $OUT/$NATIVETEST_DIR/audio_statistics_tests/audio_statistics_tests /system/bin
adb shell /system/bin/audio_statistics_tests

echo "audio_timestampverifier tests"
adb push $OUT/$NATIVETEST_DIR/audio_timestampverifier_tests/audio_timestampverifier_tests /system/bin
adb shell /system/bin/audio_timestampverifier_tests

echo "audio_variadic tests"
adb push $OUT/$NATIVETEST_DIR/audio_variadic_tests/audio_variadic_tests /system/bin
adb shell /system/bin/audio_variadic_tests

echo "audio_logplot tests"
adb push $OUT/$NATIVETEST_DIR/audio_logplot_tests/audio_logplot_tests /system/bin
adb shell /system/bin/audio_logplot_tests

if [ -f "$OUT/$BENCHMARK_DIR/statistics_benchmark/statistics_benchmark" ]; then
    echo "benchmarking_statistics"
    adb push $OUT/$BENCHMARK_DIR/statistics_benchmark/statistics_benchmark /system/bin
    adb shell /system/bin/statistics_benchmark
fi

if [ -f "$OUT/$BENCHMARK_DIR/primitives_benchmark/primitives_benchmark" ]; then
    echo "benchmarking primitives"
    adb push $OUT/$BENCHMARK_DIR/primitives_benchmark/primitives_benchmark /system/bin
    adb shell /system/bin/primitives_benchmark
fi

echo "audio_mel_aggregator tests"
adb push $OUT/$NATIVETEST_DIR/audio_mel_aggregator_tests/audio_mel_aggregator_tests /system/bin
adb shell /system/bin/audio_mel_aggregator_tests

echo "audio_mel_processor tests"
adb push $OUT/$NATIVETEST_DIR/audio_mel_processor_tests/audio_mel_processor_tests /system/bin
adb shell /system/bin/audio_mel_processor_tests
