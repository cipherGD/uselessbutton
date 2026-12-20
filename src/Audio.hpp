#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace click {
    // Owned by the menu. The decoded samples stay immutable during playback.
    class Audio {
    public:
        Audio();
        ~Audio();
        bool load(std::span<std::uint8_t const> bytes, int pitch, int volume);
        bool open();
        void trigger();
        void render(std::span<float> output);

    private:
        struct Output;
        std::vector<float> m_samples;
        std::atomic<unsigned> m_pending{0};
        std::array<std::size_t, 4> m_cursors{};
        unsigned m_next = 0;
        std::unique_ptr<Output> m_output;
    };
}
