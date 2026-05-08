#include <catch2/catch_test_macros.hpp>
#include "ppu.hpp"

TEST_CASE("PPU initializes cleanly", "[ppu]") {
    PPU ppu; ppu.initialize();
    REQUIRE(ppu.ly        == 0);
    REQUIRE(ppu.lcdc      == 0x91);
    REQUIRE(ppu.frameReady == false);
}

TEST_CASE("PPU framebuffer initializes to white", "[ppu]") {
    PPU ppu; ppu.initialize();
    REQUIRE(ppu.framebuffer[0] == 0xFFFFFFFF);
    REQUIRE(ppu.framebuffer[GB_SCREEN_W * GB_SCREEN_H - 1] == 0xFFFFFFFF);
}

TEST_CASE("PPU screen dimensions correct", "[ppu]") {
    REQUIRE(GB_SCREEN_W == 160);
    REQUIRE(GB_SCREEN_H == 144);
}
