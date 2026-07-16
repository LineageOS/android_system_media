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

static constexpr audio_channel_mask_t kAmbisonicsChannelMasks[] = {
    AUDIO_CHANNEL_ACN_ORDER_1,
    AUDIO_CHANNEL_ACN_ORDER_3,
    AUDIO_CHANNEL_ACN_ORDER_7,
    AUDIO_CHANNEL_ACN_ORDER_3_HRZ,
    AUDIO_CHANNEL_ACN_ORDER_7_HRZ,
};

static const char* channel_mask_to_string(audio_channel_mask_t mask) {
    if (audio_channel_mask_get_representation(mask) == AUDIO_CHANNEL_REPRESENTATION_ACN) {
        return audio_channel_acn_mask_to_string(mask);
    }
    return audio_channel_out_mask_to_string(mask);
}

/*
$ adb shell taskset 80 /data/benchmarktest64/channelmix_benchmark/channelmix_benchmark
Pixel 9 arm64 benchmark (with fast-math optimized)

---------------------------------------------------------------------------------
Benchmark                                       Time             CPU   Iterations
---------------------------------------------------------------------------------
BM_ChannelMix_Stereo/1                       1109 ns         1102 ns       473978 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_Stereo/4                       1136 ns         1130 ns       630913
BM_ChannelMix_Stereo/3                        146 ns          145 ns      4862073 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_Stereo/11                      2014 ns         2002 ns       351792 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_Stereo/786435                  2683 ns         2667 ns       265553 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_Stereo/51                       497 ns          495 ns      1416198 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_Stereo/1539                     497 ns          494 ns      1416618 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_Stereo/263                     2692 ns         2678 ns       260412 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_Stereo/786443                  3289 ns         3271 ns       209790 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_Stereo/786439                  3290 ns         3272 ns       215525 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_Stereo/55                      3075 ns         3058 ns       228737 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_Stereo/786447                  3836 ns         3814 ns       183381 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_Stereo/63                      1107 ns         1101 ns       635900 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_Stereo/1551                    1107 ns         1101 ns       635595 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_Stereo/319                     3843 ns         3820 ns       179736 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_Stereo/786495                  1172 ns         1166 ns       600410 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_Stereo/1599                    1134 ns         1128 ns       620309 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_Stereo/184383                  1219 ns         1214 ns       576103 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_Stereo/788031                  1304 ns         1297 ns       539604 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_Stereo/185919                  1315 ns         1307 ns       535566 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_Stereo/7534087                 6500 ns         6463 ns       108332 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_Stereo/51303999                1573 ns         1564 ns       447405 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_Stereo/16777215                4718 ns         4689 ns       148051 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_5Point1/1                      1692 ns         1684 ns       415462 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_5Point1/4                      1693 ns         1684 ns       415724
BM_ChannelMix_5Point1/3                       540 ns          537 ns      1294186 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_5Point1/11                     2595 ns         2580 ns       271784 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_5Point1/786435                 3145 ns         3126 ns       223938 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_5Point1/51                      881 ns          876 ns       798256 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_5Point1/1539                    881 ns          876 ns       798450 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_5Point1/263                    3140 ns         3122 ns       223791 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_5Point1/786443                 3765 ns         3744 ns       187589 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_5Point1/786439                 3779 ns         3757 ns       186183 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_5Point1/55                     3789 ns         3767 ns       186086 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_5Point1/786447                 4485 ns         4459 ns       157310 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_5Point1/63                      767 ns          762 ns       918109 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_5Point1/1551                    767 ns          762 ns       918127 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_5Point1/319                    5026 ns         4998 ns       139543 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_5Point1/786495                  749 ns          745 ns       939194 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_5Point1/1599                    749 ns          745 ns       939185 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_5Point1/184383                  973 ns          968 ns       723283 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_5Point1/788031                 1032 ns         1026 ns       687759 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_5Point1/185919                 1123 ns         1117 ns       626459 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_5Point1/7534087                8843 ns         8792 ns        79646 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_5Point1/51303999               1634 ns         1624 ns       430985 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_5Point1/16777215               3666 ns         3644 ns       192147 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1/1                      1542 ns         1533 ns       456718 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1/4                      1542 ns         1533 ns       456747
BM_ChannelMix_7Point1/3                       752 ns          747 ns       916896 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1/11                     2429 ns         2416 ns       289225 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1/786435                 3076 ns         3060 ns       228665 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1/51                      638 ns          634 ns      1115760 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1/1539                   3108 ns         3092 ns       227440 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1/263                    3115 ns         3097 ns       225596 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1/786443                 3583 ns         3563 ns       196792 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1/786439                 3581 ns         3561 ns       196051 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1/55                     3601 ns         3581 ns       195736 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1/786447                 4139 ns         4116 ns       169204 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1/63                      763 ns          759 ns       918342 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1/1551                   4111 ns         4094 ns       172532 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1/319                    4794 ns         4751 ns       147086 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1/786495                  522 ns          520 ns      1359631 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1/1599                    509 ns          507 ns      1370331 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1/184383                  977 ns          972 ns       720339 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1/788031                  780 ns          776 ns       908123 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1/185919                  983 ns          978 ns       717760 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1/7534087                8703 ns         8655 ns        80882 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1/51303999               1466 ns         1457 ns       485361 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1/16777215               3804 ns         3784 ns       185059 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_7Point1Point4/1                1694 ns         1686 ns       413554 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_7Point1Point4/4                1704 ns         1695 ns       408721
BM_ChannelMix_7Point1Point4/3                1000 ns          994 ns       693385 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_7Point1Point4/11               3183 ns         3164 ns       221238 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_7Point1Point4/786435           3973 ns         3952 ns       176909 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_7Point1Point4/51                959 ns          954 ns       734349 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_7Point1Point4/1539             3969 ns         3949 ns       176992 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_7Point1Point4/263              4014 ns         3991 ns       177147 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_7Point1Point4/786443           4869 ns         4840 ns       144337 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_7Point1Point4/786439           4877 ns         4855 ns       144574 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_7Point1Point4/55               4868 ns         4839 ns       144391 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_7Point1Point4/786447           5719 ns         5686 ns       120421 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_7Point1Point4/63                960 ns          954 ns       725982 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_7Point1Point4/1551             5692 ns         5659 ns       123652 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_7Point1Point4/319              6506 ns         6473 ns       108145 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_7Point1Point4/786495            863 ns          858 ns       815896 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_7Point1Point4/1599              863 ns          858 ns       815168 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_7Point1Point4/184383            949 ns          944 ns       741735 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_7Point1Point4/788031            901 ns          897 ns       789516 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_7Point1Point4/185919            889 ns          883 ns       782244 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_7Point1Point4/7534087         11438 ns        11377 ns        61308 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_7Point1Point4/51303999         1551 ns         1543 ns       454164 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_7Point1Point4/16777215         4105 ns         4083 ns       170799 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_9Point1Point6/1                2122 ns         2111 ns       333133 AUDIO_CHANNEL_OUT_MONO
BM_ChannelMix_9Point1Point6/4                2130 ns         2121 ns       331614
BM_ChannelMix_9Point1Point6/3                1192 ns         1186 ns       578754 AUDIO_CHANNEL_OUT_STEREO
BM_ChannelMix_9Point1Point6/11               4073 ns         4053 ns       172734 AUDIO_CHANNEL_OUT_2POINT1
BM_ChannelMix_9Point1Point6/786435           5111 ns         5084 ns       137855 AUDIO_CHANNEL_OUT_2POINT0POINT2
BM_ChannelMix_9Point1Point6/51               1183 ns         1177 ns       594307 AUDIO_CHANNEL_OUT_QUAD
BM_ChannelMix_9Point1Point6/1539             5108 ns         5081 ns       137850 AUDIO_CHANNEL_OUT_QUAD_SIDE
BM_ChannelMix_9Point1Point6/263              5124 ns         5100 ns       137343 AUDIO_CHANNEL_OUT_SURROUND
BM_ChannelMix_9Point1Point6/786443           6179 ns         6146 ns       113779 AUDIO_CHANNEL_OUT_2POINT1POINT2
BM_ChannelMix_9Point1Point6/786439           6186 ns         6150 ns       113795 AUDIO_CHANNEL_OUT_3POINT0POINT2
BM_ChannelMix_9Point1Point6/55               6188 ns         6152 ns       113710 AUDIO_CHANNEL_OUT_PENTA
BM_ChannelMix_9Point1Point6/786447           7168 ns         7129 ns        98184 AUDIO_CHANNEL_OUT_3POINT1POINT2
BM_ChannelMix_9Point1Point6/63               1183 ns         1177 ns       594815 AUDIO_CHANNEL_OUT_5POINT1
BM_ChannelMix_9Point1Point6/1551             7175 ns         7131 ns        98092 AUDIO_CHANNEL_OUT_5POINT1_SIDE
BM_ChannelMix_9Point1Point6/319              8286 ns         8236 ns        84933 AUDIO_CHANNEL_OUT_6POINT1
BM_ChannelMix_9Point1Point6/786495           1534 ns         1525 ns       458541 AUDIO_CHANNEL_OUT_5POINT1POINT2
BM_ChannelMix_9Point1Point6/1599              767 ns          763 ns       917681 AUDIO_CHANNEL_OUT_7POINT1
BM_ChannelMix_9Point1Point6/184383           1151 ns         1144 ns       611700 AUDIO_CHANNEL_OUT_5POINT1POINT4
BM_ChannelMix_9Point1Point6/788031           1151 ns         1144 ns       611211 AUDIO_CHANNEL_OUT_7POINT1POINT2
BM_ChannelMix_9Point1Point6/185919           1151 ns         1144 ns       611846 AUDIO_CHANNEL_OUT_7POINT1POINT4
BM_ChannelMix_9Point1Point6/7534087         14056 ns        13972 ns        50104 AUDIO_CHANNEL_OUT_13POINT_360RA
BM_ChannelMix_9Point1Point6/51303999         1174 ns         1167 ns       602514 AUDIO_CHANNEL_OUT_9POINT1POINT6
BM_ChannelMix_9Point1Point6/16777215         4344 ns         4327 ns       161287 AUDIO_CHANNEL_OUT_22POINT2
BM_ChannelMix_Acn_Order1/1073741828           319 ns          318 ns      2110662 AUDIO_CHANNEL_ACN_ORDER_1
BM_ChannelMix_Acn_Order1/1073741840          2063 ns         2051 ns       342074 AUDIO_CHANNEL_ACN_ORDER_3
BM_ChannelMix_Acn_Order1/1073741888          2098 ns         2086 ns       337573 AUDIO_CHANNEL_ACN_ORDER_7
BM_ChannelMix_Acn_Order1/1073742343          3267 ns         3248 ns       215286 AUDIO_CHANNEL_ACN_ORDER_3_HRZ
BM_ChannelMix_Acn_Order1/1073742351          3310 ns         3292 ns       213045 AUDIO_CHANNEL_ACN_ORDER_7_HRZ
BM_ChannelMix_Acn_Order3/1073741828          3654 ns         3633 ns       193016 AUDIO_CHANNEL_ACN_ORDER_1
BM_ChannelMix_Acn_Order3/1073741840          1445 ns         1437 ns       488398 AUDIO_CHANNEL_ACN_ORDER_3
BM_ChannelMix_Acn_Order3/1073741888          2436 ns         2424 ns       289529 AUDIO_CHANNEL_ACN_ORDER_7
BM_ChannelMix_Acn_Order3/1073742343         10942 ns        10881 ns        62870 AUDIO_CHANNEL_ACN_ORDER_3_HRZ
BM_ChannelMix_Acn_Order3/1073742351         10944 ns        10888 ns        64365 AUDIO_CHANNEL_ACN_ORDER_7_HRZ
BM_ChannelMix_Acn_Order7/1073741828         10697 ns        10638 ns        65552 AUDIO_CHANNEL_ACN_ORDER_1
BM_ChannelMix_Acn_Order7/1073741840          4187 ns         4165 ns       161558 AUDIO_CHANNEL_ACN_ORDER_3
BM_ChannelMix_Acn_Order7/1073741888          6122 ns         6085 ns       116464 AUDIO_CHANNEL_ACN_ORDER_7
BM_ChannelMix_Acn_Order7/1073742343         30961 ns        30662 ns        22720 AUDIO_CHANNEL_ACN_ORDER_3_HRZ
BM_ChannelMix_Acn_Order7/1073742351         34796 ns        34600 ns        20255 AUDIO_CHANNEL_ACN_ORDER_7_HRZ
BM_ChannelMix_Acn_Order3Hrz/1073741828       5192 ns         5164 ns       135289 AUDIO_CHANNEL_ACN_ORDER_1
BM_ChannelMix_Acn_Order3Hrz/1073741840       5764 ns         5730 ns       121986 AUDIO_CHANNEL_ACN_ORDER_3
BM_ChannelMix_Acn_Order3Hrz/1073741888       5909 ns         5876 ns       122215 AUDIO_CHANNEL_ACN_ORDER_7
BM_ChannelMix_Acn_Order3Hrz/1073742343        571 ns          569 ns      1230611 AUDIO_CHANNEL_ACN_ORDER_3_HRZ
BM_ChannelMix_Acn_Order3Hrz/1073742351       3259 ns         3240 ns       215576 AUDIO_CHANNEL_ACN_ORDER_7_HRZ
BM_ChannelMix_Acn_Order7Hrz/1073741828       8459 ns         8412 ns        81665 AUDIO_CHANNEL_ACN_ORDER_1
BM_ChannelMix_Acn_Order7Hrz/1073741840       9054 ns         9005 ns        77631 AUDIO_CHANNEL_ACN_ORDER_3
BM_ChannelMix_Acn_Order7Hrz/1073741888      12011 ns        11941 ns        60464 AUDIO_CHANNEL_ACN_ORDER_7
BM_ChannelMix_Acn_Order7Hrz/1073742343       4298 ns         4275 ns       163597 AUDIO_CHANNEL_ACN_ORDER_3_HRZ
BM_ChannelMix_Acn_Order7Hrz/1073742351       1353 ns         1346 ns       526607 AUDIO_CHANNEL_ACN_ORDER_7_HRZ
*/

template<audio_channel_mask_t OUTPUT_CHANNEL_MASK>
static void BenchmarkChannelMix(benchmark::State& state) {
    const audio_channel_mask_t channelMask = static_cast<audio_channel_mask_t>(state.range(0));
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
    state.SetLabel(channel_mask_to_string(channelMask));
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

static void ChannelMixPositionArgs(benchmark::internal::Benchmark* b) {
    for (auto mask : kChannelPositionMasks) {
        b->Args({static_cast<int64_t>(mask)});
    }
}

static void ChannelMixAmbisonicsArgs(benchmark::internal::Benchmark* b) {
    for (auto mask : kAmbisonicsChannelMasks) {
        b->Args({static_cast<int64_t>(mask)});
    }
}

BENCHMARK(BM_ChannelMix_Stereo)->Apply(ChannelMixPositionArgs);

BENCHMARK(BM_ChannelMix_5Point1)->Apply(ChannelMixPositionArgs);

BENCHMARK(BM_ChannelMix_7Point1)->Apply(ChannelMixPositionArgs);

BENCHMARK(BM_ChannelMix_7Point1Point4)->Apply(ChannelMixPositionArgs);

BENCHMARK(BM_ChannelMix_9Point1Point6)->Apply(ChannelMixPositionArgs);

static void BM_ChannelMix_Acn_Order1(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_ACN_ORDER_1>(state);
}
static void BM_ChannelMix_Acn_Order3(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_ACN_ORDER_3>(state);
}
static void BM_ChannelMix_Acn_Order7(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_ACN_ORDER_7>(state);
}
static void BM_ChannelMix_Acn_Order3Hrz(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_ACN_ORDER_3_HRZ>(state);
}
static void BM_ChannelMix_Acn_Order7Hrz(benchmark::State& state) {
    BenchmarkChannelMix<AUDIO_CHANNEL_ACN_ORDER_7_HRZ>(state);
}

BENCHMARK(BM_ChannelMix_Acn_Order1)->Apply(ChannelMixAmbisonicsArgs);
BENCHMARK(BM_ChannelMix_Acn_Order3)->Apply(ChannelMixAmbisonicsArgs);
BENCHMARK(BM_ChannelMix_Acn_Order7)->Apply(ChannelMixAmbisonicsArgs);
BENCHMARK(BM_ChannelMix_Acn_Order3Hrz)->Apply(ChannelMixAmbisonicsArgs);
BENCHMARK(BM_ChannelMix_Acn_Order7Hrz)->Apply(ChannelMixAmbisonicsArgs);

BENCHMARK_MAIN();
