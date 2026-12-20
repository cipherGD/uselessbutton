#include "Audio.hpp"
#include <algorithm>
#include <cmath>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_FLAC
#define MA_NO_NULL
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
#undef STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

namespace click {
    constexpr unsigned rate = 48000;
    constexpr unsigned channels = 2;

    struct Audio::Output {
        ma_device device{};
        bool initialized = false;
        ~Output() {
            if (initialized) ma_device_uninit(&device);
        }
    };

    Audio::Audio() = default;
    Audio::~Audio() = default;

    bool Audio::load(std::span<std::uint8_t const> bytes, int pitch, int volume) {
        if (m_output) return false;
        m_samples.clear();
        m_cursors.fill(0);
        if (bytes.empty() || bytes.size() > 2 * 1024 * 1024) return false;

        // Resample once, then play at 48 kHz to apply pitch without per-click work.
        auto decodeRate = rate * 100 / std::clamp(pitch, 65, 150);
        auto config = ma_decoder_config_init(ma_format_f32, channels, decodeRate);
        ma_decoder decoder{};
        if (ma_decoder_init_memory(bytes.data(), bytes.size(), &config, &decoder) != MA_SUCCESS)
            return false;

        auto limit = decodeRate * 3;
        ma_uint64 frames = 0;
        m_samples.resize((limit + 1) * channels);
        auto result = ma_decoder_read_pcm_frames(&decoder, m_samples.data(), limit + 1, &frames);
        ma_decoder_uninit(&decoder);
        if ((result != MA_SUCCESS && result != MA_AT_END) || !frames || frames > limit) {
            m_samples.clear();
            return false;
        }
        m_samples.resize(frames * channels);
        float gain = std::clamp(volume, 0, 100) / 100.f;
        for (auto& sample : m_samples)
            sample = std::isfinite(sample) ? std::clamp(sample, -1.f, 1.f) * gain : 0.f;
        m_cursors.fill(m_samples.size());
        m_pending.store(0);
        return true;
    }

    bool Audio::open() {
        if (m_samples.empty()) return false;
        if (m_output && ma_device_is_started(&m_output->device)) return true;
        m_output.reset();
        auto output = std::make_unique<Output>();
        auto config = ma_device_config_init(ma_device_type_playback);
        config.playback.format = ma_format_f32;
        config.playback.channels = channels;
        config.sampleRate = rate;
        config.periodSizeInMilliseconds = 10;
        config.pUserData = this;
        config.dataCallback = [](ma_device* device, void* out, const void*, ma_uint32 frames) {
            static_cast<Audio*>(device->pUserData)->render({static_cast<float*>(out), frames * channels});
        };
        if (ma_device_init(nullptr, &config, &output->device) != MA_SUCCESS) return false;
        output->initialized = true;
        if (ma_device_start(&output->device) != MA_SUCCESS) return false;
        m_output = std::move(output);
        return true;
    }

    void Audio::trigger() {
        m_pending.fetch_add(1, std::memory_order_relaxed);
    }

    // Only the audio thread touches the cursors. No file I/O, locks or allocation.
    void Audio::render(std::span<float> output) {
        auto taps = std::min<unsigned>(m_pending.exchange(0), static_cast<unsigned>(m_cursors.size()));
        for (unsigned i = 0; i < taps; ++i) {
            m_cursors[m_next] = 0;
            m_next = (m_next + 1) % m_cursors.size();
        }
        std::fill(output.begin(), output.end(), 0.f);
        for (auto& cursor : m_cursors) {
            auto n = std::min(output.size(), m_samples.size() - cursor);
            for (std::size_t i = 0; i < n; ++i) output[i] += m_samples[cursor++];
        }
        for (auto& sample : output) sample = std::clamp(sample, -1.f, 1.f);
    }
}
