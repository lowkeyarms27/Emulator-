#include "cpu.hpp"
#include "mmu.hpp"
#include "interrupts.hpp"

void CPU::initialize() {
    // Post-boot ROM register state
    reg.af = 0x01B0;
    reg.bc = 0x0013;
    reg.de = 0x00D8;
    reg.hl = 0x014D;
    reg.sp = 0xFFFE;
    reg.pc = 0x0100;
    ime     = false;
    halted  = false;
    stopped = false;
}

uint8_t CPU::fetchByte(MMU& mmu) {
    return mmu.read(reg.pc++);
}

uint16_t CPU::fetchWord(MMU& mmu) {
    uint16_t lo = fetchByte(mmu);
    uint16_t hi = fetchByte(mmu);
    return (hi << 8) | lo;
}

void CPU::push(uint16_t val, MMU& mmu) {
    mmu.write(--reg.sp, val >> 8);
    mmu.write(--reg.sp, val & 0xFF);
}

uint16_t CPU::pop(MMU& mmu) {
    uint16_t lo = mmu.read(reg.sp++);
    uint16_t hi = mmu.read(reg.sp++);
    return (hi << 8) | lo;
}

int CPU::step(MMU& mmu) {
    handleInterrupts(mmu);
    if (halted) return 4;

    uint8_t opcode = fetchByte(mmu);
    return executeOpcode(opcode, mmu);
}

void CPU::handleInterrupts(MMU& mmu) {
    uint8_t pending = mmu.ie & mmu.ifl & 0x1F;
    if (!pending) return;

    if (halted) halted = false;
    if (!ime)   return;

    ime = false;
    for (int i = 0; i < 5; ++i) {
        if (pending & (1 << i)) {
            mmu.ifl &= ~(1 << i);
            push(reg.pc, mmu);
            reg.pc = 0x0040 + (i * 8);
            break;
        }
    }
}

int CPU::executeOpcode(uint8_t opcode, MMU& mmu) {
    // TODO: implement all opcodes — agent fills this in
    (void)opcode; (void)mmu;
    return 4;
}

int CPU::executeCB(MMU& mmu) {
    // TODO: implement CB-prefixed opcodes — agent fills this in
    (void)mmu;
    return 4;
}
