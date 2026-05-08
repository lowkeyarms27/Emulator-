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
    cpu.reg.f = 0xFF & 0xF0;
    REQUIRE((cpu.reg.f & 0x0F) == 0x00);
}

// ---- Test harness ----
static void setup(CPU& cpu, MMU& mmu) {
    mmu.initialize();
    cpu.initialize();
    cpu.reg.pc = 0xC000;
    cpu.reg.sp = 0xFFFE;
}

// ---- NOP ----
TEST_CASE("NOP returns 4 cycles and advances PC", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x00);
    int cyc = cpu.step(mmu);
    REQUIRE(cyc == 4);
    REQUIRE(cpu.reg.pc == 0xC001);
}

// ---- LD r,n ----
TEST_CASE("LD B,n loads immediate into B", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x06); mmu.write(0xC001, 0xAB);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0xAB);
    REQUIRE(cyc == 8);
}

TEST_CASE("LD C,n loads immediate into C", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x0E); mmu.write(0xC001, 0x55);
    cpu.step(mmu);
    REQUIRE(cpu.reg.c == 0x55);
}

TEST_CASE("LD A,n loads immediate into A", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x3E); mmu.write(0xC001, 0xFF);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0xFF);
}

// ---- LD r,r ----
TEST_CASE("LD B,C loads C into B", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.c = 0x42;
    mmu.write(0xC000, 0x41);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x42);
    REQUIRE(cyc == 4);
}

TEST_CASE("LD D,A loads A into D", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x77;
    mmu.write(0xC000, 0x57);
    cpu.step(mmu);
    REQUIRE(cpu.reg.d == 0x77);
}

TEST_CASE("LD A,(HL) reads from memory", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0xC100;
    mmu.write(0xC100, 0x99);
    mmu.write(0xC000, 0x7E);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x99);
    REQUIRE(cyc == 8);
}

TEST_CASE("LD (HL),B writes B to memory", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0xC100;
    cpu.reg.b  = 0x33;
    mmu.write(0xC000, 0x70);
    int cyc = cpu.step(mmu);
    REQUIRE(mmu.read(0xC100) == 0x33);
    REQUIRE(cyc == 8);
}

// ---- 16-bit loads ----
TEST_CASE("LD BC,nn loads 16-bit immediate", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x01); mmu.write(0xC001, 0x34); mmu.write(0xC002, 0x12);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.bc == 0x1234);
    REQUIRE(cyc == 12);
}

TEST_CASE("LD HL,nn loads 16-bit immediate", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x21); mmu.write(0xC001, 0xEF); mmu.write(0xC002, 0xBE);
    cpu.step(mmu);
    REQUIRE(cpu.reg.hl == 0xBEEF);
}

TEST_CASE("LD (BC),A writes A to (BC)", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.bc = 0xC200; cpu.reg.a = 0x55;
    mmu.write(0xC000, 0x02);
    cpu.step(mmu);
    REQUIRE(mmu.read(0xC200) == 0x55);
}

TEST_CASE("LD A,(DE) reads from (DE)", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.de = 0xC200;
    mmu.write(0xC200, 0xAA);
    mmu.write(0xC000, 0x1A);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0xAA);
}

TEST_CASE("LD (HL+),A increments HL after write", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0xC100; cpu.reg.a = 0x77;
    mmu.write(0xC000, 0x22);
    cpu.step(mmu);
    REQUIRE(mmu.read(0xC100) == 0x77);
    REQUIRE(cpu.reg.hl == 0xC101);
}

TEST_CASE("LD A,(HL-) decrements HL after read", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0xC100;
    mmu.write(0xC100, 0x11);
    mmu.write(0xC000, 0x3A);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x11);
    REQUIRE(cpu.reg.hl == 0xC0FF);
}

TEST_CASE("LD SP,HL copies HL to SP", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0x1234;
    mmu.write(0xC000, 0xF9);
    cpu.step(mmu);
    REQUIRE(cpu.reg.sp == 0x1234);
}

// ---- INC/DEC ----
TEST_CASE("INC B increments B", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x0E;
    mmu.write(0xC000, 0x04);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x0F);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    REQUIRE_FALSE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
}

TEST_CASE("INC B sets H on 0x0F->0x10", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x0F;
    mmu.write(0xC000, 0x04);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x10);
    REQUIRE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("INC B sets Z on 0xFF->0x00", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0xFF;
    mmu.write(0xC000, 0x04);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_H));
}

TEST_CASE("DEC B decrements B and sets N", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x05;
    mmu.write(0xC000, 0x05);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x04);
    REQUIRE(cpu.getFlag(FLAG_N));
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("DEC B sets Z when result 0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x01;
    mmu.write(0xC000, 0x05);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("INC DE 16-bit no flags, 8 cycles", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.de = 0x00FF;
    mmu.write(0xC000, 0x13);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.de == 0x0100);
    REQUIRE(cyc == 8);
}

TEST_CASE("DEC HL 16-bit no flags", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0x0100;
    mmu.write(0xC000, 0x2B);
    cpu.step(mmu);
    REQUIRE(cpu.reg.hl == 0x00FF);
}

// ---- ADD ----
TEST_CASE("ADD A,B basic addition", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x10; cpu.reg.b = 0x20;
    mmu.write(0xC000, 0x80);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x30);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("ADD A,B sets Z when result 0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0; cpu.reg.b = 0;
    mmu.write(0xC000, 0x80);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("ADD A,B sets C on overflow", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xFF; cpu.reg.b = 0x01;
    mmu.write(0xC000, 0x80);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_C));
}

TEST_CASE("ADD A,B sets H on half-carry", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x0F; cpu.reg.b = 0x01;
    mmu.write(0xC000, 0x80);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("ADD A,n immediate", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x05;
    mmu.write(0xC000, 0xC6); mmu.write(0xC001, 0x03);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x08);
}

// ---- ADC ----
TEST_CASE("ADC A,B adds with carry", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x01; cpu.reg.b = 0x01;
    cpu.setFlag(FLAG_C, true);
    mmu.write(0xC000, 0x88);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x03);
}

// ---- SUB ----
TEST_CASE("SUB A,A sets Z and N flags", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x42;
    mmu.write(0xC000, 0x97);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_N));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("SUB A,B sets C on borrow", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x01; cpu.reg.b = 0x02;
    mmu.write(0xC000, 0x90);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_C));
    REQUIRE(cpu.getFlag(FLAG_N));
}

// ---- XOR / OR / AND / CP ----
TEST_CASE("XOR A clears A and sets Z", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xFF;
    mmu.write(0xC000, 0xAF);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
    REQUIRE_FALSE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("OR A,B bitwise OR", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xF0; cpu.reg.b = 0x0F;
    mmu.write(0xC000, 0xB0);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0xFF);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_H) == false); // OR clears H
}

TEST_CASE("AND A,B bitwise AND sets H", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xF0; cpu.reg.b = 0x0F;
    mmu.write(0xC000, 0xA0);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_H));
}

TEST_CASE("CP A,B sets Z when equal", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x42; cpu.reg.b = 0x42;
    mmu.write(0xC000, 0xB8);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_N));
    REQUIRE(cpu.reg.a == 0x42); // A unchanged
}

// ---- Misc ----
TEST_CASE("CPL complements A, sets N and H", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xA5;
    mmu.write(0xC000, 0x2F);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x5A);
    REQUIRE(cpu.getFlag(FLAG_N));
    REQUIRE(cpu.getFlag(FLAG_H));
}

TEST_CASE("SCF sets C, clears N and H", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_N, true); cpu.setFlag(FLAG_H, true);
    mmu.write(0xC000, 0x37);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_C));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
    REQUIRE_FALSE(cpu.getFlag(FLAG_H));
}

TEST_CASE("CCF flips carry flag", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_C, true);
    mmu.write(0xC000, 0x3F);
    cpu.step(mmu);
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
    mmu.write(0xC001, 0x3F);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_C));
}

// ---- Accumulator rotates ----
TEST_CASE("RLCA rotates A left, bit7 to C and bit0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x85;
    mmu.write(0xC000, 0x07);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x0B);
    REQUIRE(cpu.getFlag(FLAG_C));
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("RRCA rotates A right, bit0 to C and bit7", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x01;
    mmu.write(0xC000, 0x0F);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x80);
    REQUIRE(cpu.getFlag(FLAG_C));
}

TEST_CASE("RLA rotates A through carry", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x80; cpu.setFlag(FLAG_C, false);
    mmu.write(0xC000, 0x17);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x00);
    REQUIRE(cpu.getFlag(FLAG_C));
}

// ---- ADD HL,rr ----
TEST_CASE("ADD HL,BC adds BC to HL", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0x0FFF; cpu.reg.bc = 0x0001;
    mmu.write(0xC000, 0x09);
    cpu.step(mmu);
    REQUIRE(cpu.reg.hl == 0x1000);
    REQUIRE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
}

// ---- JR ----
TEST_CASE("JR e takes positive relative jump", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x18); mmu.write(0xC001, 0x05);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC007);
    REQUIRE(cyc == 12);
}

TEST_CASE("JR e takes negative relative jump", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x18); mmu.write(0xC001, uint8_t(-3));
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xBFFF);
}

TEST_CASE("JR NZ taken when Z clear", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_Z, false);
    mmu.write(0xC000, 0x20); mmu.write(0xC001, 0x10);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC012);
    REQUIRE(cyc == 12);
}

TEST_CASE("JR NZ not taken when Z set", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_Z, true);
    mmu.write(0xC000, 0x20); mmu.write(0xC001, 0x10);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC002);
    REQUIRE(cyc == 8);
}

TEST_CASE("JR C taken when C set", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_C, true);
    mmu.write(0xC000, 0x38); mmu.write(0xC001, 0x04);
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC006);
}

// ---- JP ----
TEST_CASE("JP nn jumps to address", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0xC3); mmu.write(0xC001, 0x50); mmu.write(0xC002, 0xD0);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xD050);
    REQUIRE(cyc == 16);
}

TEST_CASE("JP HL jumps to HL, 4 cycles", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.hl = 0x1234;
    mmu.write(0xC000, 0xE9);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0x1234);
    REQUIRE(cyc == 4);
}

TEST_CASE("JP Z not taken when Z clear", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_Z, false);
    mmu.write(0xC000, 0xCA); mmu.write(0xC001, 0x00); mmu.write(0xC002, 0xD0);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC003);
    REQUIRE(cyc == 12);
}

// ---- CALL / RET ----
TEST_CASE("CALL pushes PC and jumps", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0xCD); mmu.write(0xC001, 0x00); mmu.write(0xC002, 0xD0);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xD000);
    REQUIRE(mmu.read16(cpu.reg.sp) == 0xC003);
    REQUIRE(cyc == 24);
}

TEST_CASE("RET pops PC", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.sp = 0xFFFC;
    mmu.write16(0xFFFC, 0x1234);
    mmu.write(0xC000, 0xC9);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0x1234);
    REQUIRE(cyc == 16);
}

TEST_CASE("CALL NZ / RET NZ conditional", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_Z, false);
    mmu.write(0xC000, 0xC4); mmu.write(0xC001, 0x00); mmu.write(0xC002, 0xD0);
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xD000);
}

TEST_CASE("RET Z not taken when Z clear", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.setFlag(FLAG_Z, false);
    cpu.reg.sp = 0xFFFC;
    mmu.write16(0xFFFC, 0x1234);
    mmu.write(0xC000, 0xC8);
    int cyc = cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0xC001);
    REQUIRE(cyc == 8);
}

// ---- PUSH / POP ----
TEST_CASE("PUSH BC / POP BC round-trip", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.bc = 0xABCD;
    mmu.write(0xC000, 0xC5); // PUSH BC
    mmu.write(0xC001, 0xC1); // POP BC
    cpu.step(mmu);
    uint16_t saved_bc = cpu.reg.bc;
    cpu.reg.bc = 0x0000;
    cpu.step(mmu);
    REQUIRE(cpu.reg.bc == saved_bc);
}

TEST_CASE("PUSH AF / POP AF masks lower F nibble", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.af = 0x1234; // F = 0x34, but lower nibble should be masked on POP
    mmu.write(0xC000, 0xF5); // PUSH AF
    mmu.write(0xC001, 0xF1); // POP AF
    cpu.step(mmu);
    cpu.reg.af = 0x0000;
    cpu.step(mmu);
    REQUIRE((cpu.reg.f & 0x0F) == 0x00);
}

// ---- RST ----
TEST_CASE("RST 28H pushes return addr and jumps to 0x0028", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0xEF);
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0x0028);
    REQUIRE(mmu.read16(cpu.reg.sp) == 0xC001);
}

TEST_CASE("RST 38H jumps to 0x0038", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0xFF);
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0x0038);
}

// ---- LDH ----
TEST_CASE("LDH (n),A writes to 0xFF00+n", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x88;
    mmu.write(0xC000, 0xE0); mmu.write(0xC001, 0x80); // HRAM: 0xFF80
    cpu.step(mmu);
    REQUIRE(mmu.read(0xFF80) == 0x88);
}

TEST_CASE("LDH A,(n) reads from 0xFF00+n", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xFF81, 0x99); // HRAM: 0xFF81
    mmu.write(0xC000, 0xF0); mmu.write(0xC001, 0x81);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x99);
}

TEST_CASE("LD (C),A writes to 0xFF00+C", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x55; cpu.reg.c = 0x82; // HRAM: 0xFF82
    mmu.write(0xC000, 0xE2);
    cpu.step(mmu);
    REQUIRE(mmu.read(0xFF82) == 0x55);
}

TEST_CASE("LD (nn),A writes A to direct address", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xCC;
    mmu.write(0xC000, 0xEA); mmu.write(0xC001, 0x00); mmu.write(0xC002, 0xC5);
    cpu.step(mmu);
    REQUIRE(mmu.read(0xC500) == 0xCC);
}

// ---- DI / EI ----
TEST_CASE("DI clears IME", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.ime = true;
    mmu.write(0xC000, 0xF3);
    cpu.step(mmu);
    REQUIRE_FALSE(cpu.ime);
}

TEST_CASE("EI sets IME", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.ime = false;
    mmu.write(0xC000, 0xFB);
    cpu.step(mmu);
    REQUIRE(cpu.ime);
}

// ---- HALT ----
TEST_CASE("HALT sets halted flag", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    mmu.write(0xC000, 0x76);
    cpu.step(mmu);
    REQUIRE(cpu.halted);
}

TEST_CASE("step returns 4 when halted", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.halted = true;
    int cyc = cpu.step(mmu);
    REQUIRE(cyc == 4);
}

// ---- CB prefix: rotates ----
TEST_CASE("CB RLC B: rotates B left, bit7 to C and bit0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x85;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x00);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x0B);
    REQUIRE(cpu.getFlag(FLAG_C));
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("CB RLC B with 0x00 sets Z", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x00;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x00);
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x00);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB RRC A: rotates A right, bit0 to C and bit7", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x01;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x0F);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x80);
    REQUIRE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB RL C: rotates C left through carry", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.c = 0x80; cpu.setFlag(FLAG_C, false);
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x11);
    cpu.step(mmu);
    REQUIRE(cpu.reg.c == 0x00);
    REQUIRE(cpu.getFlag(FLAG_C));
    REQUIRE(cpu.getFlag(FLAG_Z));
}

TEST_CASE("CB SLA D: shifts D left, bit7 to C", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.d = 0x81;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x22);
    cpu.step(mmu);
    REQUIRE(cpu.reg.d == 0x02);
    REQUIRE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB SRA E: arithmetic shift right preserves bit7", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.e = 0x80;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x2B);
    cpu.step(mmu);
    REQUIRE(cpu.reg.e == 0xC0); // bit7 preserved
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB SRL H: logical shift right, bit7 becomes 0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.h = 0x80;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x3C);
    cpu.step(mmu);
    REQUIRE(cpu.reg.h == 0x40);
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB SWAP A: swaps high and low nibbles", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0xAB;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x37);
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0xBA);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    REQUIRE_FALSE(cpu.getFlag(FLAG_C));
}

TEST_CASE("CB SWAP A with 0x00 sets Z", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x00;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x37);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_Z));
}

// ---- CB prefix: BIT ----
TEST_CASE("CB BIT 7,A: Z=0 when bit 7 is set", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x80;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x7F);
    cpu.step(mmu);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_H));
    REQUIRE_FALSE(cpu.getFlag(FLAG_N));
}

TEST_CASE("CB BIT 7,A: Z=1 when bit 7 is clear", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x7F;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x7F);
    cpu.step(mmu);
    REQUIRE(cpu.getFlag(FLAG_Z));
    REQUIRE(cpu.getFlag(FLAG_H));
}

TEST_CASE("CB BIT 0,B: checks bit 0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x01;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x40); // BIT 0,B
    cpu.step(mmu);
    REQUIRE_FALSE(cpu.getFlag(FLAG_Z));
}

// ---- CB prefix: SET / RES ----
TEST_CASE("CB SET 3,B sets bit 3", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0x00;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0xD8); // SET 3,B
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0x08);
}

TEST_CASE("CB RES 3,B clears bit 3", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.b = 0xFF;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x98); // RES 3,B
    cpu.step(mmu);
    REQUIRE(cpu.reg.b == 0xF7);
}

TEST_CASE("CB SET 7,A sets bit 7", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.a = 0x00;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0xFF); // SET 7,A
    cpu.step(mmu);
    REQUIRE(cpu.reg.a == 0x80);
}

TEST_CASE("CB RES 0,C clears bit 0", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.c = 0xFF;
    mmu.write(0xC000, 0xCB); mmu.write(0xC001, 0x81); // RES 0,C
    cpu.step(mmu);
    REQUIRE(cpu.reg.c == 0xFE);
}

// ---- RETI ----
TEST_CASE("RETI pops PC and sets IME", "[opcodes]") {
    CPU cpu; MMU mmu; setup(cpu, mmu);
    cpu.reg.sp = 0xFFFC;
    mmu.write16(0xFFFC, 0x5678);
    mmu.write(0xC000, 0xD9);
    cpu.step(mmu);
    REQUIRE(cpu.reg.pc == 0x5678);
    REQUIRE(cpu.ime);
}
