/*
 * Copyright 2021 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <audio_utils/ChannelMix.h>

#include <random>
#include <vector>

#include <benchmark/benchmark.h>
#include <log/log.h>

static constexpr audio_channel_mask_t kChannelPositionMasks[] = {
    AUDIO_CHANNEL_OUT_FRONT_LEFT,
    AUDIO_CHANNEL_OUT_FRONT_CENTER,
    AUDIO_CHANNEL_OUT_STEREO,
    AUDIO_CHANNEL_OUT_2POINT1,
    AUDIO_CHANNEL_OUT_2POINT0POINT2,
    AUDIO_CHANNEL_OUT_QUAD, // AUDIO_CHANNEL_OUT_QUAD_BACK
    AUDIO_CHANNEL_OUT_QUAD_SIDE,
    AUDIO_CHANNEL_OUT_SURROUND,
    AUDIO_CHANNEL_OUT_2POINT1POINT2,
    AUDIO_CHANNEL_OUT_3POINT0POINT2,
    AUDIO_CHANNEL_OUT_PENTA,
    AUDIO_CHANNEL_OUT_3POINT1POINT2,
    AUDIO_CHANNEL_OUT_5POINT1, // AUDIO_CHANNEL_OUT_5POINT1_BACK
    AUDIO_CHANNEL_OUT_5POINT1_SIDE,
    AUDIO_CHANNEL_OUT_6POINT1,
    AUDIO_CHANNEL_OUT_5POINT1POINT2,
    AUDIO_CHANNEL_OUT_7POINT1,
    AUDIO_CHANNEL_OUT_5POINT1POINT4,
    AUDIO_CHANNEL_OUT_7POINT1POINT2,
    AUDIO_CHANNEL_OUT_7POINT1POINT4,
    AUDIO_CHANNEL_OUT_13POINT0,
    AUDIO_CHANNEL_OUT_9POINT1POINT6,
    AUDIO_CHANNEL_OUT_22POINT2,
};

/*
$ adb shell taskset 80 /data/benchmarktest64/channelmix_benchmark/channelmix_benchmark
Pixel 9 arm64 benchmark (with fast-math optimized)

-------------------------------------------------------------------------
Benchmark                               Time             CPU   Iterations
-------------------------------------------------------------------------
BM_ChannelMix_Stereo/0               1449 ns         1437 ns       392221 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_Stereo/1               1478 ns         1469 ns       479103
BM_ChannelMix_Stereo/2                146 ns          145 ns      4829092 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_Stereo/3               2039 ns         2027 ns       351845 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_Stereo/4               2767 ns         2752 ns       256235 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_Stereo/5                497 ns          494 ns      1416133 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_Stereo/6                497 ns          494 ns      1418512 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_Stereo/7               2778 ns         2763 ns       251318 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_Stereo/8               3332 ns         3311 ns       225684 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_Stereo/9               3312 ns         3293 ns       211442 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_Stereo/10              3316 ns         3297 ns       212162 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_Stereo/11              3844 ns         3823 ns       183188 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_Stereo/12              1107 ns         1101 ns       635725 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_Stereo/13              1107 ns         1101 ns       635767 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_Stereo/14              4435 ns         4409 ns       158861 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_Stereo/15              1172 ns         1165 ns       600642 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_Stereo/16              1133 ns         1127 ns       621085 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_Stereo/17              1220 ns         1214 ns       576620 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_Stereo/18              1304 ns         1297 ns       539515 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_Stereo/19              1314 ns         1307 ns       531366 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_Stereo/20              6462 ns         6426 ns       108931 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_Stereo/21              1571 ns         1563 ns       447827 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_Stereo/22              4715 ns         4688 ns       148513 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_5Point1/0              1375 ns         1368 ns       512108 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_5Point1/1              1372 ns         1365 ns       512174
BM_ChannelMix_5Point1/2               536 ns          533 ns      1292054 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_5Point1/3              2597 ns         2583 ns       270973 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_5Point1/4              3137 ns         3122 ns       224051 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_5Point1/5               884 ns          879 ns       796000 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_5Point1/6               880 ns          876 ns       799511 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_5Point1/7              3142 ns         3125 ns       223848 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_5Point1/8              3746 ns         3727 ns       188099 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_5Point1/9              3762 ns         3741 ns       187987 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_5Point1/10             3763 ns         3742 ns       187234 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_5Point1/11             4487 ns         4462 ns       157235 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_5Point1/12              767 ns          762 ns       917656 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_5Point1/13              767 ns          762 ns       918263 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_5Point1/14             5024 ns         4998 ns       140103 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_5Point1/15              749 ns          745 ns       939190 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_5Point1/16              750 ns          745 ns       939297 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_5Point1/17              977 ns          968 ns       723147 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_5Point1/18             1001 ns          995 ns       703498 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_5Point1/19             1123 ns         1117 ns       626463 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_5Point1/20             8849 ns         8798 ns        79543 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_5Point1/21             1634 ns         1625 ns       430639 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_5Point1/22             3747 ns         3727 ns       187827 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1/0              1542 ns         1533 ns       456413 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1/1              1541 ns         1532 ns       456843
BM_ChannelMix_7Point1/2               577 ns          574 ns      1218209 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1/3              2425 ns         2411 ns       290254 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1/4              3076 ns         3058 ns       228824 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1/5               639 ns          635 ns      1115744 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1/6              3093 ns         3075 ns       228798 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1/7              3091 ns         3074 ns       228779 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1/8              3577 ns         3557 ns       197123 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1/9              3560 ns         3540 ns       196929 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1/10             3590 ns         3571 ns       197176 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1/11             4171 ns         4150 ns       169018 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1/12              767 ns          762 ns       918515 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1/13             4128 ns         4104 ns       171398 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1/14             4770 ns         4746 ns       147395 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1/15              530 ns          527 ns      1315026 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1/16              536 ns          533 ns      1310047 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1/17              980 ns          974 ns       722978 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1/18              778 ns          773 ns       903961 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1/19              978 ns          974 ns       718638 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1/20             8692 ns         8642 ns        80946 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1/21             1456 ns         1448 ns       487044 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1/22             3802 ns         3780 ns       185121 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1Point4/0        1924 ns         1914 ns       365324 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1Point4/1        1933 ns         1924 ns       365959
BM_ChannelMix_7Point1Point4/2        1001 ns          996 ns       690071 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1Point4/3        3190 ns         3172 ns       220893 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1Point4/4        3985 ns         3963 ns       176665 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1Point4/5         963 ns          958 ns       730630 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1Point4/6        3986 ns         3964 ns       176429 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1Point4/7        4015 ns         3992 ns       176510 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1Point4/8        4868 ns         4840 ns       144536 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1Point4/9        4878 ns         4851 ns       144806 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1Point4/10       4878 ns         4856 ns       144163 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1Point4/11       5716 ns         5684 ns       123944 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1Point4/12        959 ns          954 ns       733575 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1Point4/13       5662 ns         5633 ns       124033 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1Point4/14       6511 ns         6475 ns       108185 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1Point4/15        863 ns          858 ns       815648 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1Point4/16        863 ns          858 ns       814416 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1Point4/17        946 ns          941 ns       744081 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1Point4/18        899 ns          895 ns       803046 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1Point4/19        876 ns          871 ns       799747 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1Point4/20      11440 ns        11383 ns        61490 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1Point4/21       1550 ns         1541 ns       453851 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1Point4/22       4108 ns         4085 ns       170677 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_9Point1Point6/0        2108 ns         2098 ns       332580 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_9Point1Point6/1        2116 ns         2104 ns       335993
BM_ChannelMix_9Point1Point6/2        1514 ns         1506 ns       452970 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_9Point1Point6/3        4089 ns         4065 ns       172191 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_9Point1Point6/4        5128 ns         5099 ns       137423 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_9Point1Point6/5        1205 ns         1199 ns       571335 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_9Point1Point6/6        5127 ns         5098 ns       137338 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_9Point1Point6/7        5130 ns         5102 ns       137201 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_9Point1Point6/8        6171 ns         6136 ns       113854 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_9Point1Point6/9        6178 ns         6143 ns       113822 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_9Point1Point6/10       6176 ns         6139 ns       114023 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_9Point1Point6/11       7181 ns         7139 ns        98080 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_9Point1Point6/12       1273 ns         1266 ns       553000 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_9Point1Point6/13       7177 ns         7135 ns        98096 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_9Point1Point6/14       8275 ns         8226 ns        85065 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_9Point1Point6/15       1155 ns         1144 ns       611422 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_9Point1Point6/16       1151 ns         1144 ns       611243 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_9Point1Point6/17       1151 ns         1144 ns       611862 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_9Point1Point6/18       1150 ns         1144 ns       611558 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_9Point1Point6/19       1151 ns         1144 ns       611675 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_9Point1Point6/20      14050 ns        13970 ns        50057 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_9Point1Point6/21       1172 ns         1165 ns       602525 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_9Point1Point6/22       4355 ns         4329 ns       160701 AUDIO_CHANNEL_OUT_22POINT2
*/

template<audio_channel_mask_t OUTPUT_CHANNEL_MASK>
static void BenchmarkChannelMix(benchmark::State& state) {
    const audio_channel_mask_t channelMask = kChannelPositionMasks[state.range(0)];
    using namespace ::android::audio_utils::channels;
    ChannelMix<OUTPUT_CHANNEL_MASK> channelMix(channelMask);
    const size_t outChannels = audio_channel_count_from_out_mask(OUTPUT_CHANNEL_MASK);
    constexpr size_t frameCount = 1024;
    size_t inChannels = audio_channel_count_from_out_mask(channelMask);
    std::vector<float> input(inChannels * frameCount);
    std::vector<float> output(outChannels * frameCount);
    constexpr float amplitude = 0.01f;

    std::minstd_rand gen(channelMask);
    std::uniform_real_distribution<> dis(-amplitude, amplitude);
    for (auto& in : input) {
        in = dis(gen);
    }

    assert(channelMix.getInputChannelMask() != AUDIO_CHANNEL_NONE);
    // Run the test
    for (auto _ : state) {
        benchmark::DoNotOptimize(input.data());
        benchmark::DoNotOptimize(output.data());
        channelMix.process(input.data(), output.data(), frameCount, false /* accumulate */);
        benchmark::ClobberMemory();
    }

    state.SetComplexityN(inChannels);
    state.SetLabel(audio_channel_out_mask_to_string(channelMask));
}

static void BM_ChannelMix_Stereo(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_OUT_STEREO>(state);
}

static void BM_ChannelMix_5Point1(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_OUT_5POINT1>(state);
}

static void BM_ChannelMix_7Point1(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_OUT_7POINT1>(state);
}

static void BM_ChannelMix_7Point1Point4(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_OUT_7POINT1POINT4>(state);
}

static void BM_ChannelMix_9Point1Point6(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_OUT_9POINT1POINT6>(state);
}

static void ChannelMixArgs(benchmark::internal::Benchmark* b) {
    for (int i = 0; i < (int)std::size(kChannelPositionMasks); i++) {
        b->Args({i});
    }
}

BENCHMARK(BM_ChannelMix_Stereo)->Apply(ChannelMixArgs);

BENCHMARK(BM_ChannelMix_5Point1)->Apply(ChannelMixArgs);

BENCHMARK(BM_ChannelMix_7Point1)->Apply(ChannelMixArgs);

BENCHMARK(BM_ChannelMix_7Point1Point4)->Apply(ChannelMixArgs);

BENCHMARK(BM_ChannelMix_9Point1Point6)->Apply(ChannelMixArgs);

BENCHMARK_MAIN();
