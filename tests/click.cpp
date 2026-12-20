#include "../src/Click.hpp"

#include <cassert>
#include <fstream>
#include <iostream>

using namespace std::literals;

int main() {
    click::JumpPress press;
    assert(!press.update(false, true, true));
    assert(!press.update(true, false, true));   // P2
    assert(!press.update(true, true, false));   // Left or right
    assert(press.update(true, true, true));
    assert(!press.update(true, true, true));    // Key repeat
    assert(!press.update(false, false, true));
    assert(!press.update(false, true, false));
    assert(!press.update(true, true, true));    // Still holding P1 jump
    assert(!press.update(false, true, true));
    assert(press.update(true, true, true));
    press = {};
    assert(press.update(true, true, true));     // First press after restart

    static_assert(click::gain(.5f, 70) == .35f);
    static_assert(click::gain(1.f, 0) == 0.f);
    static_assert(click::gain(0.f, 100) == 0.f);
    static_assert(click::gain(1.5f, 150) == 1.f);
    static_assert(click::soundFile("Klick") == "click.wav"sv);
    static_assert(click::soundFile("Tock") == "tock.wav"sv);
    static_assert(click::soundFile("Pop") == "pop.wav"sv);
    static_assert(click::menuID("Oben rechts") == "top-right-menu"sv);
    static_assert(click::menuID("Links") == "side-menu"sv);
    static_assert(click::menuID("Rechts") == "right-side-menu"sv);

    for (auto file : {click::shapeFile("Kreis"), click::shapeFile("Kachel"),
                      click::shapeFile("Sechseck"), "cursor.png"}) {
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
    std::cout << "Input transitions, volume, presets and PNG guards passed.\n";
}
