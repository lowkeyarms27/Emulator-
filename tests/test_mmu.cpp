#include <catch2/catch_test_macros.hpp>
#include "mmu.hpp"

TEST_CASE("MMU initializes cleanly", "[mmu]") {
    MMU mmu; mmu.initialize();
    REQUIRE(mmu.ie  == 0x00);
    REQUIRE(mmu.ifl == 0xE1);
}

TEST_CASE("MMU WRAM read/write", "[mmu]") {
    MMU mmu; mmu.initialize();
    mmu.write(0xC000, 0x42);
    REQUIRE(mmu.read(0xC000) == 0x42);
}

TEST_CASE("MMU HRAM read/write", "[mmu]") {
    MMU mmu; mmu.initialize();
    mmu.write(0xFF80, 0xAB);
    REQUIRE(mmu.read(0xFF80) == 0xAB);
}

TEST_CASE("MMU IE register", "[mmu]") {
    MMU mmu; mmu.initialize();
    mmu.write(0xFFFF, 0x1F);
    REQUIRE(mmu.read(0xFFFF) == 0x1F);
}

TEST_CASE("MMU interrupt request sets flag", "[mmu]") {
    MMU mmu; mmu.initialize();
    mmu.ifl = 0x00;
    mmu.requestInterrupt(INT_VBLANK);
    REQUIRE(mmu.ifl & INT_VBLANK);
}

TEST_CASE("MMU 16-bit read/write", "[mmu]") {
    MMU mmu; mmu.initialize();
    mmu.write16(0xC000, 0x1234);
    REQUIRE(mmu.read16(0xC000) == 0x1234);
}
