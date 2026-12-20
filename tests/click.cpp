#include "../src/Audio.hpp"
#include "../src/Click.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace std::literals;

static std::vector<std::uint8_t> readFile(std::string const& file) {
    std::ifstream input(file, std::ios::binary);
    assert(input);
    return {std::istreambuf_iterator<char>(input), {}};
}

static float peak(std::span<float const> samples) {
    float maximum = 0;
    for (auto v : samples) {
        assert(std::isfinite(v) && std::abs(v) <= 1.f);
        maximum = std::max(maximum, std::abs(v));
    }
    return maximum;
}

static void checkAudio(std::string const& path) {
    auto bytes = readFile(path);
    click::Audio audio;
    assert(audio.load(bytes, 100, 50));
    std::array<float, 960> block{};  // 10 ms of stereo
    audio.render(block);
    assert(peak(block) == 0);
    audio.trigger();
    audio.render(block);
    auto first = peak(block);
    assert(first > .3f);
    std::cout << path << " first 10 ms peak: " << first << '\n';
    for (int i = 0; i < 12; ++i) {
        audio.trigger();
        audio.render(block);
        assert(peak(block) > .25f);
    }
    for (int i = 0; i < 30; ++i) audio.render(block);
    assert(peak(block) == 0);
    assert(audio.load(bytes, 100, 25));
    audio.trigger();
    audio.render(block);
    assert(std::abs(peak(block) * 2.f - first) < .001f);
    for (int pitch : {65, 150}) {
        assert(audio.load(bytes, pitch, 100));
        audio.trigger();
        audio.render(block);
        assert(peak(block) > .25f);
    }
    assert(audio.load(bytes, 100, 0));
    audio.trigger();
    audio.render(block);
    assert(peak(block) == 0);
}

int main(int argc, char** argv) {
    static_assert(click::increment(0) == 1);
    static_assert(click::increment(UINT64_MAX) == UINT64_MAX);
    assert(click::formatCount(0) == "0");
    assert(click::formatCount(999) == "999");
    assert(click::formatCount(click::increment(999)) == "1,000");
    assert(click::formatCount(12345678) == "12,345,678");
    assert(click::formatCount(UINT64_MAX) == "18,446,744,073,709,551,615");

    static_assert(click::englishChoice("Klick") == "Click");
    static_assert(click::englishChoice("Tock") == "Tock");
    static_assert(click::englishChoice("Pop") == "Pop");
    static_assert(click::englishChoice("Oben rechts") == "Top right");
    static_assert(click::englishChoice("Links") == "Left");
    static_assert(click::englishChoice("Rechts") == "Right");
    static_assert(click::englishChoice("Kreis") == "Circle");
    static_assert(click::englishChoice("Kachel") == "Tile");
    static_assert(click::englishChoice("Sechseck") == "Hexagon");
    static_assert(click::soundFile("Mouse") == "mouse.wav"sv);
    static_assert(click::soundFile("Click") == "click.wav"sv);
    static_assert(click::soundFile("Tock") == "tock.wav"sv);
    static_assert(click::soundFile("Pop") == "pop.wav"sv);
    static_assert(click::menuID("Top right") == "top-right-menu"sv);
    static_assert(click::menuID("Left") == "side-menu"sv);
    static_assert(click::menuID("Right") == "right-side-menu"sv);
    static_assert(click::shapeFile("Tile") == "tile.png"sv);

    for (auto preset : {"Mouse", "Click", "Tock", "Pop"}) checkAudio("resources/"s + click::soundFile(preset));
    for (int i = 1; i < argc; ++i) checkAudio(argv[i]);
    click::Audio invalid;
    assert(!invalid.load({}, 100, 90));
    assert(!invalid.load(readFile("resources/cursor.png"), 100, 90));
    auto wav = readFile("resources/click.wav");
    wav.resize(44 + 48000 * 2 * 4);
    // Expand the fixture to four seconds, just beyond the custom sound limit.
    for (int i = 0; i < 4; ++i) {
        wav[4+i] = (wav.size() - 8) >> (8*i);
        wav[40+i] = (wav.size() - 44) >> (8*i);
    }
    assert(!invalid.load(wav, 100, 90));

    for (auto file : {click::shapeFile("Circle"), click::shapeFile("Tile"),
                      click::shapeFile("Hexagon"), "cursor.png"}) {
        std::ifstream input("resources/"s + file, std::ios::binary);
        std::array<std::uint8_t, 33> data{};
        input.read(reinterpret_cast<char*>(data.data()), data.size());
        assert(input && click::fitsPng(data));
        assert(!click::fitsPng(std::span(data).first(32)));
        data[19] = 0;
        assert(!click::fitsPng(data));          // Zero width
        data[18] = 4;
        assert(click::fitsPng(data));           // 1024 px
        data[19] = 1;
        assert(!click::fitsPng(data));          // 1025 px
        data[19] = 0;
        data[20] = 128;
        assert(!click::fitsPng(data));          // Huge height
        data[20] = 0;
        data[0] = 0;
        assert(!click::fitsPng(data));
    }
    std::cout << "Counter, playback, volume, pitch and PNG guards passed.\n";
}
