cmake_minimum_required(VERSION 3.20)
project(gb-emu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.6.0
)
FetchContent_MakeAvailable(Catch2)

add_library(gb_core STATIC
    src/cpu.cpp
    src/mmu.cpp
    src/ppu.cpp
    src/timer.cpp
    src/interrupts.cpp
    src/joypad.cpp
    src/cartridge.cpp
    src/apu.cpp
    src/display.cpp
)
target_include_directories(gb_core PUBLIC src)
target_link_libraries(gb_core PUBLIC SDL2::SDL2)

add_executable(gb-emu src/main.cpp)
target_link_libraries(gb-emu PRIVATE gb_core SDL2::SDL2main)

enable_testing()
add_subdirectory(tests)
