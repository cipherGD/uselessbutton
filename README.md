# Useless Button · Cipher

Klick

**Windows x64 · Geometry Dash 2.2091 · Geode 6.1.0**

Close the game, replace the previous `lukashaas28.uselessbutton.geode` in
`Geometry Dash/geode/mods`, then restart. Keep just one copy.

Click the button in the main menu. The total starts at zero in v1.1 and
saves with Geode. There are no gameplay hooks.

Open the mod settings for **Click**, **Tock** or **Pop**, independent click
volume, pitch and button style. Reset a custom file to return to the presets.

## Build and test

Run **Actions → Useless Button (Windows)** for a Windows build, or build
with Geode SDK 6.1, Geode CLI 4.0.1+ and CMake 3.25+.

```sh
cmake -S . -B build-tests -DCLICK_TESTS_ONLY=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Local mod built with AI assistance. Audio uses [miniaudio](https://github.com/mackron/miniaudio)
and [stb_vorbis](https://github.com/nothings/stb).
