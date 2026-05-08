#include <catch2/catch_test_macros.hpp>
#include "cartridge.hpp"
#include <fstream>
#include <cstdio>

static void writeTestROM(const char* path) {
    std::vector<uint8_t> rom(0x150, 0x00);
    // Nintendo logo (required)
    uint8_t logo[] = {
        0xCE,0xED,0x66,0x66,0xCC,0x0D,0x00,0x0B,
        0x03,0x73,0x00,0x83,0x00,0x0C,0x00,0x0D,
        0x00,0x08,0x11,0x1F,0x88,0x89,0x00,0x0E,
        0xDC,0xCC,0x6E,0xE6,0xDD,0xDD,0xD9,0x99,
        0xBB,0xBB,0x67,0x63,0x6E,0x0E,0xEC,0xCC,
        0xDD,0xDC,0x99,0x9F,0xBB,0xB9,0x33,0x3E
    };
    std::memcpy(&rom[0x104], logo, sizeof(logo));
    std::memcpy(&rom[0x134], "TESTROM\0", 8);
    rom[0x147] = 0x00; // ROM only
    rom[0x149] = 0x00; // no RAM

    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<char*>(rom.data()), rom.size());
}

TEST_CASE("Cartridge loads valid ROM", "[cartridge]") {
    const char* path = "test_rom.gb";
    writeTestROM(path);
    Cartridge cart;
    REQUIRE(cart.load(path));
    std::remove(path);
}

TEST_CASE("Cartridge rejects missing file", "[cartridge]") {
    Cartridge cart;
    REQUIRE_FALSE(cart.load("nonexistent.gb"));
}

TEST_CASE("Cartridge reads ROM bank 0", "[cartridge]") {
    const char* path = "test_rom2.gb";
    writeTestROM(path);
    Cartridge cart;
    cart.load(path);
    REQUIRE(cart.read(0x0000) == 0x00);
    std::remove(path);
}
