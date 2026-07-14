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
Pixel 9 arm64 benchmark

-------------------------------------------------------------------------
Benchmark                               Time             CPU   Iterations
-------------------------------------------------------------------------
BM_ChannelMix_Stereo/0               1452 ns         1439 ns       386282 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_Stereo/1               1478 ns         1472 ns       475708
BM_ChannelMix_Stereo/2                380 ns          378 ns      1859283 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_Stereo/3               2024 ns         2013 ns       353132 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_Stereo/4               2688 ns         2672 ns       263315 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_Stereo/5                641 ns          637 ns      1100036 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_Stereo/6                641 ns          637 ns      1097764 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_Stereo/7               2693 ns         2676 ns       261482 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_Stereo/8               3077 ns         3060 ns       228780 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_Stereo/9               3074 ns         3058 ns       228907 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_Stereo/10              3075 ns         3057 ns       228521 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_Stereo/11              3461 ns         3440 ns       203523 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_Stereo/12              1247 ns         1240 ns       564439 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_Stereo/13              1247 ns         1240 ns       564108 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_Stereo/14              3844 ns         3822 ns       183120 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_Stereo/15              1353 ns         1345 ns       519465 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_Stereo/16              1333 ns         1325 ns       527853 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_Stereo/17              1831 ns         1820 ns       384586 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_Stereo/18              1847 ns         1837 ns       381376 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_Stereo/19              2178 ns         2166 ns       322934 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_Stereo/20              6459 ns         6425 ns       108967 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_Stereo/21              2748 ns         2732 ns       256256 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_Stereo/22              6731 ns         6695 ns       104434 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_5Point1/0              1372 ns         1364 ns       511765 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_5Point1/1              1372 ns         1365 ns       511582
BM_ChannelMix_5Point1/2               925 ns          921 ns       759907 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_5Point1/3              2598 ns         2584 ns       271050 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_5Point1/4              3142 ns         3124 ns       224310 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_5Point1/5              1645 ns         1636 ns       427778 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_5Point1/6              1645 ns         1636 ns       428008 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_5Point1/7              3139 ns         3123 ns       223776 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_5Point1/8              3743 ns         3723 ns       187753 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_5Point1/9              3745 ns         3725 ns       188292 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_5Point1/10             3773 ns         3753 ns       187792 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_5Point1/11             4498 ns         4470 ns       157063 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_5Point1/12             2648 ns         2634 ns       265815 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_5Point1/13             2649 ns         2634 ns       265800 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_5Point1/14             5038 ns         5009 ns       139841 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_5Point1/15             2946 ns         2929 ns       238765 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_5Point1/16             2944 ns         2929 ns       239010 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_5Point1/17             3400 ns         3379 ns       207132 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_5Point1/18             3299 ns         3282 ns       213299 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_5Point1/19             3863 ns         3840 ns       182210 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_5Point1/20             8843 ns         8793 ns        79605 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_5Point1/21             5316 ns         5291 ns       132291 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_5Point1/22            18800 ns        18702 ns        37425 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1/0              1541 ns         1533 ns       456786 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1/1              1541 ns         1533 ns       456694
BM_ChannelMix_7Point1/2              1092 ns         1087 ns       642950 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1/3              2426 ns         2414 ns       289951 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1/4              3075 ns         3060 ns       228686 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1/5              1952 ns         1942 ns       360686 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1/6              3078 ns         3062 ns       228700 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1/7              3074 ns         3059 ns       228879 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1/8              3576 ns         3557 ns       200331 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1/9              3591 ns         3571 ns       197724 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1/10             3576 ns         3555 ns       196953 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1/11             4225 ns         4201 ns       167062 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1/12             3057 ns         3040 ns       230314 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1/13             4148 ns         4126 ns       170121 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1/14             4828 ns         4798 ns       145977 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1/15             3419 ns         3400 ns       205730 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1/16             3422 ns         3402 ns       205833 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1/17             3705 ns         3685 ns       190025 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1/18             3811 ns         3790 ns       184631 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1/19             4553 ns         4527 ns       154652 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1/20             8699 ns         8648 ns        80907 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1/21             6041 ns         6006 ns       116519 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1/22            21988 ns        21866 ns        31987 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1Point4/0        1923 ns         1915 ns       365783 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1Point4/1        1924 ns         1914 ns       365225
BM_ChannelMix_7Point1Point4/2        1606 ns         1597 ns       433393 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1Point4/3        3198 ns         3180 ns       220174 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1Point4/4        4002 ns         3979 ns       177541 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1Point4/5        3992 ns         3968 ns       175130 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1Point4/6        3964 ns         3941 ns       177216 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1Point4/7        4000 ns         3977 ns       177639 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1Point4/8        4862 ns         4834 ns       144774 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1Point4/9        4860 ns         4833 ns       144181 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1Point4/10       4879 ns         4850 ns       144181 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1Point4/11       5716 ns         5683 ns       121740 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1Point4/12       5211 ns         5183 ns       135024 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1Point4/13       5665 ns         5631 ns       124420 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1Point4/14       6525 ns         6486 ns       107943 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1Point4/15       6919 ns         6882 ns       101625 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1Point4/16       6830 ns         6791 ns       103031 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1Point4/17       8780 ns         8732 ns        79870 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1Point4/18       7734 ns         7693 ns        90935 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1Point4/19       5485 ns         5456 ns       128193 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1Point4/20      11432 ns        11371 ns        61566 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1Point4/21       7322 ns         7281 ns        96150 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1Point4/22      27866 ns        27711 ns        25269 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_9Point1Point6/0        2101 ns         2089 ns       334913 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_9Point1Point6/1        2103 ns         2091 ns       335050
BM_ChannelMix_9Point1Point6/2        1739 ns         1729 ns       400295 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_9Point1Point6/3        4088 ns         4067 ns       172139 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_9Point1Point6/4        5108 ns         5081 ns       137717 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_9Point1Point6/5        4303 ns         4277 ns       161359 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_9Point1Point6/6        5111 ns         5086 ns       138489 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_9Point1Point6/7        5107 ns         5077 ns       137649 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_9Point1Point6/8        6177 ns         6144 ns       114162 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_9Point1Point6/9        6193 ns         6135 ns       114074 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_9Point1Point6/10       6170 ns         6137 ns       114024 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_9Point1Point6/11       7181 ns         7139 ns        98081 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_9Point1Point6/12       5354 ns         5323 ns       131243 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_9Point1Point6/13       7169 ns         7128 ns        98191 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_9Point1Point6/14       8272 ns         8229 ns        85142 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_9Point1Point6/15       8369 ns         8325 ns        82433 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_9Point1Point6/16       6833 ns         6797 ns       102223 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_9Point1Point6/17       9014 ns         8965 ns        77671 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_9Point1Point6/18       8825 ns         8773 ns        79432 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_9Point1Point6/19       5698 ns         5664 ns       125746 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_9Point1Point6/20      14048 ns        13972 ns        50096 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_9Point1Point6/21       8082 ns         8033 ns        87147 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_9Point1Point6/22      32650 ns        32483 ns        21549 AUDIO_CHANNEL_OUT_22POINT2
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
