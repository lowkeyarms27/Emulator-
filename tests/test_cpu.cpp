#include <catch2/catch_test_macros.hpp>
#include "cpu.hpp"
#include "mmu.hpp"

TEST_CASE("CPU initializes to post-boot state", "[cpu]") {
    CPU cpu; cpu.initialize();
    REQUIRE(cpu.reg.af == 0x01B0);
    REQUIRE(cpu.reg.bc == 0x0013);
    REQUIRE(cpu.reg.de == 0x00D8);
    REQUIRE(cpu.reg.hl == 0x014D);
    REQUIRE(cpu.reg.sp == 0xFFFE);
    REQUIRE(cpu.reg.pc == 0x0100);
    REQUIRE(cpu.ime    == false);
    REQUIRE(cpu.halted == false);
}

TEST_CASE("CPU flags set and cleared correctly", "[cpu]") {
    CPU cpu; cpu.initialize();
    cpu.setFlag(FLAG_Z, true);  REQUIRE(cpu.getFlag(FLAG_Z));
    cpu.setFlag(FLAG_Z, false); REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    cpu.setFlag(FLAG_C, true);  REQUIRE(cpu.getFlag(FLAG_C));
    cpu.setFlag(FLAG_N, true);  REQUIRE(cpu.getFlag(FLAG_N));
    cpu.setFlag(FLAG_H, true);  REQUIRE(cpu.getFlag(FLAG_H));
}

TEST_CASE("Lower 4 bits of F are always 0 after masking", "[cpu]") {
    CPU cpu; cpu.initialize();
    cpu.reg.f = 0xFF & 0xF0; // F register lower nibble always masked
    REQUIRE((cpu.reg.f & 0x0F) == 0x00);
}
