#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace click {
    constexpr auto soundFile(std::string_view preset) {
        if (preset == "Tock") return "tock.wav";
        if (preset == "Pop") return "pop.wav";
        return "click.wav";
    }

    constexpr auto shapeFile(std::string_view shape) {
        if (shape == "Kachel") return "tile.png";
        if (shape == "Sechseck") return "hex.png";
        return "circle.png";
    }

    constexpr auto menuID(std::string_view position) {
        if (position == "Links") return "side-menu";
        if (position == "Rechts") return "right-side-menu";
        return "top-right-menu";
    }

    constexpr float gain(float sfx, int percent) {
        return std::clamp(sfx, 0.f, 1.f) * std::clamp(percent, 0, 100) / 100.f;
    }

    // Only track P1 jump transitions. Other inputs must not re-arm a held jump.
    struct JumpPress {
        bool held = false;
        bool update(bool down, bool playerOne, bool jump) {
            if (!playerOne || !jump) return false;
            bool pressed = down && !held;
            held = down;
            return pressed;
        }
    };

    // Bound the decoded allocation before giving a user-selected file to Cocos.
    constexpr bool fitsPng(std::span<std::uint8_t const> bytes) {
        constexpr std::array<std::uint8_t, 16> header{
            137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R'
        };
        if (bytes.size() < 33 || !std::equal(header.begin(), header.end(), bytes.begin()))
            return false;
        for (auto pos : {16, 20}) {
            std::uint32_t value = 0;
            for (int i = 0; i < 4; ++i) value = value * 256 + bytes[pos + i];
            if (value == 0 || value > 1024) return false;
        }
        return true;
    }
}
