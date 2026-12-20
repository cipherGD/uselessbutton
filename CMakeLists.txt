cmake_minimum_required(VERSION 3.25)
project(UselessButton VERSION 1.2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

option(CLICK_TESTS_ONLY "Run native tests without the game or SDK" OFF)
if(NOT CLICK_TESTS_ONLY)
    if(NOT DEFINED ENV{GEODE_SDK})
        message(FATAL_ERROR "Set GEODE_SDK to the path of the Geode 6.1 SDK.")
    endif()
    add_subdirectory("$ENV{GEODE_SDK}" ${CMAKE_CURRENT_BINARY_DIR}/geode)
endif()

set(AUDIO_INCLUDE "${CMAKE_CURRENT_BINARY_DIR}/audio-include")
file(MAKE_DIRECTORY "${AUDIO_INCLUDE}")
file(DOWNLOAD
    https://raw.githubusercontent.com/mackron/miniaudio/877ea4a7c2601c7b0f2a44e83dfac42e6470fea6/miniaudio.h
    "${AUDIO_INCLUDE}/miniaudio.h"
    EXPECTED_HASH SHA256=6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e
    TLS_VERIFY ON)
file(DOWNLOAD
    https://raw.githubusercontent.com/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7/stb_vorbis.c
    "${AUDIO_INCLUDE}/stb_vorbis.c"
    EXPECTED_HASH SHA256=97a8febc738e6a29fafc8d8bc557c7f17ad3db7ba6544485f59395cc6008b764
    TLS_VERIFY ON)

add_library(ClickAudio STATIC src/Audio.cpp)
target_include_directories(ClickAudio SYSTEM PRIVATE "${AUDIO_INCLUDE}")
if(CLICK_TESTS_ONLY)
    enable_testing()
    find_package(Threads REQUIRED)
    add_executable(click-test tests/click.cpp)
    target_link_libraries(click-test PRIVATE ClickAudio Threads::Threads ${CMAKE_DL_LIBS})
    add_test(NAME click-test COMMAND click-test WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    add_library(UselessButton SHARED src/main.cpp)
    target_link_libraries(UselessButton ClickAudio)
    setup_geode_mod(UselessButton)
endif()
