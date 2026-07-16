/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <algorithm>
#include <cmath>
#include <memory>

namespace android::audio_utils::channels {

/**
 * The ChannelMix code relies on sparse matrix optimization for speed.
 *
 * This requires -ffast-math to be specified.
 */


/*
 Implementation detail:

 We "compute" the channel mix matrix by constexpr computation,
 but alternatively we could use a straight 2D array initialization.

 The thought is that the channel mix matrix by computation is easier
 to keep consistent with modifications.
 */

namespace {
// A container for the channel matrix
template <audio_channel_mask_t INPUT_CHANNEL_MASK, audio_channel_mask_t OUTPUT_CHANNEL_MASK>
struct ChannelMatrixContainer {
    static inline constexpr size_t INPUT_CHANNEL_COUNT =
            audio_channel_count_from_out_mask(INPUT_CHANNEL_MASK);
    static inline constexpr size_t OUTPUT_CHANNEL_COUNT =
            audio_channel_count_from_out_mask(OUTPUT_CHANNEL_MASK);
    float f[INPUT_CHANNEL_COUNT][OUTPUT_CHANNEL_COUNT];
};

template <audio_channel_mask_t INPUT_CHANNEL_MASK, audio_channel_mask_t OUTPUT_CHANNEL_MASK>
constexpr ChannelMatrixContainer<INPUT_CHANNEL_MASK, OUTPUT_CHANNEL_MASK> computeMatrix() {
    ChannelMatrixContainer<INPUT_CHANNEL_MASK, OUTPUT_CHANNEL_MASK> channelMatrix{};
    // Compiler bug: cannot check result of this through static_assert.
    (void)fillChannelMatrix<OUTPUT_CHANNEL_MASK>(INPUT_CHANNEL_MASK, channelMatrix.f);
    return channelMatrix;
}

/**
 * Converts a channel index in ACN representation (Full or HRZ) to its corresponding
 * spherical harmonic degree l and order m.
 */
void index_to_lm(size_t idx, bool is_hrz, int &l, int &m) {
    if (is_hrz) {
        if (idx == 0) {
            l = 0;
            m = 0;
        } else {
            l = (idx + 1) / 2;
            m = (idx & 1) ? -l : l;
        }
    } else {
        l = audio_acn_int_sqrt(idx);
        m = idx - l * l - l;
    }
}

/**
 * Converts a spherical harmonic degree l and order m to its channel index
 * in ACN representation (Full or HRZ).
 */
int lm_to_index(int l, int m, bool is_hrz) {
    if (is_hrz) {
        if (l == 0) return 0;
        return 2 * l + (m < 0 ? -1 : 0);
    } else {
        return l * l + l + m;
    }
}

} // namespace

/**
 * Remixes a multichannel signal of specified number of channels
 *
 * INPUT_CHANNEL_MASK the src input.
 * OUTPUT_CHANNEL_MASK the dst output.
 * ACCUMULATE is true if the remix is added to the destination or
 *               false if the remix replaces the destination.
 *
 * \param src          multichannel audio buffer to remix
 * \param dst          remixed stereo audio samples
 * \param frameCount   number of multichannel frames to remix
 *
 * \return false if the CHANNEL_COUNT is not supported.
 */
template <audio_channel_mask_t INPUT_CHANNEL_MASK,
        audio_channel_mask_t OUTPUT_CHANNEL_MASK, bool ACCUMULATE>
bool sparseChannelMatrixMultiply(const float *src, float *dst, size_t frameCount) {
    static constexpr auto s = computeMatrix<INPUT_CHANNEL_MASK, OUTPUT_CHANNEL_MASK>();

    // matrix multiply
    if (INPUT_CHANNEL_MASK == AUDIO_CHANNEL_NONE) return false;
    for (;frameCount > 0; --frameCount) {
        float ch[s.OUTPUT_CHANNEL_COUNT]{};
        #pragma unroll
        for (size_t i = 0; i < s.INPUT_CHANNEL_COUNT; ++i) {
            const float (&array)[s.OUTPUT_CHANNEL_COUNT] = s.f[i];
            #pragma unroll
            for (size_t j = 0; j < s.OUTPUT_CHANNEL_COUNT; ++j) {
                ch[j] += array[j] * src[i];
            }
        }
        if constexpr (ACCUMULATE) {
            #pragma unroll
            for (size_t j = 0; j < s.OUTPUT_CHANNEL_COUNT; ++j) {
                ch[j] += dst[j];
            }
        }
        #pragma unroll
        for (size_t j = 0; j < s.OUTPUT_CHANNEL_COUNT; ++j) {
            dst[j] = clamp(ch[j]);
        }
        src += s.INPUT_CHANNEL_COUNT;
        dst += s.OUTPUT_CHANNEL_COUNT;
    }
    return true;
}

// Create accelerated instances

#define INSTANTIATE(INPUT_MASK, OUTPUT_MASK) \
template bool \
sparseChannelMatrixMultiply<INPUT_MASK, OUTPUT_MASK, true>( \
        const float *src, float *dst, size_t frameCount); \
template bool \
sparseChannelMatrixMultiply<INPUT_MASK, OUTPUT_MASK, false>( \
        const float *src, float *dst, size_t frameCount); \

#define INSTANTIATE_MASKS(CHANNEL) \
INSTANTIATE(AUDIO_CHANNEL_OUT_STEREO, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_QUAD_BACK, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_5POINT1_BACK, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_7POINT1, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_5POINT1POINT2, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_5POINT1POINT4, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_7POINT1POINT2, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_7POINT1POINT4, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_9POINT1POINT6, (CHANNEL)) \
INSTANTIATE(AUDIO_CHANNEL_OUT_22POINT2, (CHANNEL))

INSTANTIATE_MASKS(AUDIO_CHANNEL_OUT_STEREO)
INSTANTIATE_MASKS(AUDIO_CHANNEL_OUT_5POINT1)
INSTANTIATE_MASKS(AUDIO_CHANNEL_OUT_7POINT1)
INSTANTIATE_MASKS(AUDIO_CHANNEL_OUT_7POINT1POINT4)
INSTANTIATE_MASKS(AUDIO_CHANNEL_OUT_9POINT1POINT6)

AmbisonicsChannelMix::AmbisonicsChannelMix(audio_channel_mask_t outputChannelMask)
    : mOutputChannelCount(audio_channel_count_from_out_mask(outputChannelMask)),
      mOutputIsHrz(audio_acn_mask_is_horizontal(outputChannelMask)) {}

bool AmbisonicsChannelMix::setInputChannelMask(audio_channel_mask_t inputChannelMask) {
    if (mInputChannelMask == inputChannelMask) {
        return true;
    }
    if (!audio_acn_channel_mask_is_supported(inputChannelMask)) {
        return false;
    }
    mInputChannelMask = inputChannelMask;
    mInputChannelCount = audio_channel_count_from_out_mask(inputChannelMask);

    bool in_hrz = audio_acn_mask_is_horizontal(mInputChannelMask);
    int in_order = audio_acn_mask_to_order(mInputChannelMask);

    if (in_hrz == mOutputIsHrz) {
        mUseMapping = false;
    } else {
        mUseMapping = true;
        mMapping.resize(mOutputChannelCount);
        for (size_t dst_idx = 0; dst_idx < mOutputChannelCount; ++dst_idx) {
            int l, m;
            index_to_lm(dst_idx, mOutputIsHrz, l, m);

            // Check if present in input
            bool present = (l <= in_order);
            if (present && in_hrz) {
                present = (l == 0 && m == 0) || (std::abs(m) == l);
            }

            if (present) {
                mMapping[dst_idx] = lm_to_index(l, m, in_hrz);
            } else {
                mMapping[dst_idx] = -1;
            }
        }
    }
    return true;
}

bool AmbisonicsChannelMix::process(
        const float *src, float *dst, size_t frameCount, bool accumulate) const {
    if (mInputChannelMask == AUDIO_CHANNEL_NONE) {
        return false;
    }

    const bool inPlace = (src == dst);
    const bool isUpmix = (mInputChannelCount < mOutputChannelCount);
    const bool needTempBufBackward = inPlace && isUpmix;
    const bool needTempBufForward = inPlace && !isUpmix && mUseMapping;

    constexpr size_t MAX_ACN_CHANNELS = (AUDIO_ACN_MAX_ORDER + 1) * (AUDIO_ACN_MAX_ORDER + 1);
    constexpr size_t STACK_BUFFER_SIZE = 256;
    static_assert(STACK_BUFFER_SIZE >= MAX_ACN_CHANNELS,
                  "STACK_BUFFER_SIZE is too small for maximum supported Ambisonics order");
    if ((needTempBufBackward || needTempBufForward) && mInputChannelCount > STACK_BUFFER_SIZE) {
        return false;
    }

    if (needTempBufBackward) {
        // Safe path for in-place upmixing: process backward and copy to temp frame buffer.
        float tempSrc[STACK_BUFFER_SIZE];
        if (!mUseMapping) {
            const size_t copyChannels = mInputChannelCount;
            const size_t zeroChannels = mOutputChannelCount - mInputChannelCount;
            for (size_t i = frameCount; i > 0; --i) {
                const size_t idx = i - 1;
                const float* frameSrc = src + idx * mInputChannelCount;
                float* frameDst = dst + idx * mOutputChannelCount;
                std::copy(frameSrc, frameSrc + mInputChannelCount, tempSrc);
                if (accumulate) {
                    for (size_t j = 0; j < copyChannels; ++j) {
                        frameDst[j] = clamp(frameDst[j] + tempSrc[j]);
                    }
                } else {
                    for (size_t j = 0; j < copyChannels; ++j) {
                        frameDst[j] = clamp(tempSrc[j]);
                    }
                    std::fill_n(frameDst + copyChannels, zeroChannels, 0.f);
                }
            }
        } else {
            for (size_t i = frameCount; i > 0; --i) {
                const size_t idx = i - 1;
                const float* frameSrc = src + idx * mInputChannelCount;
                float* frameDst = dst + idx * mOutputChannelCount;
                std::copy(frameSrc, frameSrc + mInputChannelCount, tempSrc);
                if (accumulate) {
                    for (size_t j = 0; j < mOutputChannelCount; ++j) {
                        int src_idx = mMapping[j];
                        if (src_idx >= 0) {
                            frameDst[j] = clamp(frameDst[j] + tempSrc[src_idx]);
                        }
                    }
                } else {
                    for (size_t j = 0; j < mOutputChannelCount; ++j) {
                        int src_idx = mMapping[j];
                        if (src_idx >= 0) {
                            frameDst[j] = clamp(tempSrc[src_idx]);
                        } else {
                            frameDst[j] = 0.f;
                        }
                    }
                }
            }
        }
    } else if (needTempBufForward) {
        // Safe path for in-place downmixing/same-size with mapping:
        // process forward and copy to temp frame buffer.
        float tempSrc[STACK_BUFFER_SIZE];
        for (size_t i = 0; i < frameCount; ++i) {
            std::copy(src, src + mInputChannelCount, tempSrc);
            if (accumulate) {
                for (size_t j = 0; j < mOutputChannelCount; ++j) {
                    int src_idx = mMapping[j];
                    if (src_idx >= 0) {
                        dst[j] = clamp(dst[j] + tempSrc[src_idx]);
                    }
                }
            } else {
                for (size_t j = 0; j < mOutputChannelCount; ++j) {
                    int src_idx = mMapping[j];
                    if (src_idx >= 0) {
                        dst[j] = clamp(tempSrc[src_idx]);
                    } else {
                        dst[j] = 0.f;
                    }
                }
            }
            src += mInputChannelCount;
            dst += mOutputChannelCount;
        }
    } else {
        // Fast path for downmixing or non-in-place: process forward.
        if (!mUseMapping) {
            const size_t copyChannels = std::min(mInputChannelCount, mOutputChannelCount);

            if (mInputChannelCount == mOutputChannelCount) {
                const size_t totalSamples = frameCount * mInputChannelCount;
                if (accumulate) {
                    for (size_t i = 0; i < totalSamples; ++i) {
                        dst[i] = clamp(dst[i] + src[i]);
                    }
                } else {
                    for (size_t i = 0; i < totalSamples; ++i) {
                        dst[i] = clamp(src[i]);
                    }
                }
            } else {
                const size_t zeroChannels = mInputChannelCount < mOutputChannelCount ?
                        mOutputChannelCount - mInputChannelCount : 0;
                for (size_t i = 0; i < frameCount; ++i) {
                    if (accumulate) {
                        for (size_t j = 0; j < copyChannels; ++j) {
                            dst[j] = clamp(dst[j] + src[j]);
                        }
                    } else {
                        for (size_t j = 0; j < copyChannels; ++j) {
                            dst[j] = clamp(src[j]);
                        }
                        if (zeroChannels > 0) {
                            std::fill_n(dst + copyChannels, zeroChannels, 0.f);
                        }
                    }
                    src += mInputChannelCount;
                    dst += mOutputChannelCount;
                }
            }
        } else {
            for (size_t i = 0; i < frameCount; ++i) {
                if (accumulate) {
                    for (size_t j = 0; j < mOutputChannelCount; ++j) {
                        int src_idx = mMapping[j];
                        if (src_idx >= 0) {
                            dst[j] = clamp(dst[j] + src[src_idx]);
                        }
                    }
                } else {
                    for (size_t j = 0; j < mOutputChannelCount; ++j) {
                        int src_idx = mMapping[j];
                        if (src_idx >= 0) {
                            dst[j] = clamp(src[src_idx]);
                        } else {
                            dst[j] = 0.f;
                        }
                    }
                }
                src += mInputChannelCount;
                dst += mOutputChannelCount;
            }
        }
    }
    return true;
}

bool AmbisonicsChannelMix::process(const float *src, float *dst, size_t frameCount, bool accumulate,
             audio_channel_mask_t inputChannelMask) {
    return setInputChannelMask(inputChannelMask) && process(src, dst, frameCount, accumulate);
}

/* static */
std::shared_ptr<IChannelMix> IChannelMix::create(audio_channel_mask_t outputChannelMask) {
    if (audio_channel_mask_get_representation(outputChannelMask) ==
          AUDIO_CHANNEL_REPRESENTATION_ACN) {
        if (!audio_acn_channel_mask_is_supported(outputChannelMask)) {
            return {};
        }
        return std::make_shared<AmbisonicsChannelMix>(outputChannelMask);
    }
    switch (outputChannelMask) {
    case AUDIO_CHANNEL_OUT_STEREO:
        return std::make_shared<ChannelMix<AUDIO_CHANNEL_OUT_STEREO>>();
    case AUDIO_CHANNEL_OUT_5POINT1:
        return std::make_shared<ChannelMix<AUDIO_CHANNEL_OUT_5POINT1>>();
    case AUDIO_CHANNEL_OUT_7POINT1:
        return std::make_shared<ChannelMix<AUDIO_CHANNEL_OUT_7POINT1>>();
    case AUDIO_CHANNEL_OUT_7POINT1POINT4:
        return std::make_shared<ChannelMix<AUDIO_CHANNEL_OUT_7POINT1POINT4>>();
    case AUDIO_CHANNEL_OUT_9POINT1POINT6:
        return std::make_shared<ChannelMix<AUDIO_CHANNEL_OUT_9POINT1POINT6>>();
    default:
        return {};
    }
}

/* static */
bool IChannelMix::isOutputChannelMaskSupported(audio_channel_mask_t outputChannelMask) {
    if (audio_channel_mask_get_representation(outputChannelMask) ==
          AUDIO_CHANNEL_REPRESENTATION_ACN) {
        return audio_acn_channel_mask_is_supported(outputChannelMask);
    }
    switch (outputChannelMask) {
    case AUDIO_CHANNEL_OUT_STEREO:
    case AUDIO_CHANNEL_OUT_5POINT1:
    case AUDIO_CHANNEL_OUT_7POINT1:
    case AUDIO_CHANNEL_OUT_7POINT1POINT4:
    case AUDIO_CHANNEL_OUT_9POINT1POINT6:
        return true;
    default:
        return false;
    }
}

} // android::audio_utils::channels
