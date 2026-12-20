#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <string_view>

namespace click {
    // Convert display values saved by v1.0 before the settings view opens.
    constexpr std::string_view englishChoice(std::string_view value) {
        if (value == "Klick") return "Click";
        if (value == "Links") return "Left";
        if (value == "Rechts") return "Right";
        if (value == "Oben rechts") return "Top right";
        if (value == "Kreis") return "Circle";
        if (value == "Kachel") return "Tile";
        if (value == "Sechseck") return "Hexagon";
        return value;
    }

    constexpr auto soundFile(std::string_view preset) {
        if (preset == "Mouse") return "mouse.wav";
        if (preset == "Tock") return "tock.wav";
        if (preset == "Pop") return "pop.wav";
        return "click.wav";
    }

    constexpr auto shapeFile(std::string_view shape) {
        if (shape == "Tile") return "tile.png";
        if (shape == "Hexagon") return "hex.png";
        return "circle.png";
    }

    constexpr auto menuID(std::string_view position) {
        if (position == "Left") return "side-menu";
        if (position == "Right") return "right-side-menu";
        return "top-right-menu";
    }

    constexpr auto countKey = "total-clicks";

    constexpr std::uint64_t increment(std::uint64_t count) {
        return count == std::numeric_limits<std::uint64_t>::max() ? count : count + 1;
    }

    inline std::string formatCount(std::uint64_t count) {
        auto text = std::to_string(count);
        for (auto i = text.size(); i > 3; i -= 3) text.insert(i - 3, 1, ',');
        return text;
    }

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
