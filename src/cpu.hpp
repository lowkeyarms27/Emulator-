#pragma once
#include <cstdint>

class MMU;

// Sharp LR35902 — Game Boy CPU (Z80/8080 hybrid)
// Clock: 4.194304 MHz, 4 T-cycles per M-cycle

struct Registers {
    union { struct { uint8_t f, a; }; uint16_t af; };
    union { struct { uint8_t c, b; }; uint16_t bc; };
    union { struct { uint8_t e, d; }; uint16_t de; };
    union { struct { uint8_t l, h; }; uint16_t hl; };
    uint16_t sp{};
    uint16_t pc{};
};

// F register flag bits
constexpr uint8_t FLAG_Z = 0x80; // Zero
constexpr uint8_t FLAG_N = 0x40; // Subtract
constexpr uint8_t FLAG_H = 0x20; // Half-carry
constexpr uint8_t FLAG_C = 0x10; // Carry

class CPU {
public:
    Registers reg{};
    bool      ime{};        // interrupt master enable
    bool      halted{};
    bool      stopped{};
    int       cycles{};     // T-cycles consumed this step

    void  initialize();
    int   step(MMU& mmu);   // execute one instruction, return T-cycles

    // flag helpers
    bool  getFlag(uint8_t flag) const { return (reg.f & flag) != 0; }
    void  setFlag(uint8_t flag, bool v) { v ? (reg.f |= flag) : (reg.f &= ~flag); }

private:
    int  executeOpcode(uint8_t opcode, MMU& mmu);
    int  executeCB(MMU& mmu);
    void handleInterrupts(MMU& mmu);

    // operand helpers
    uint8_t  fetchByte(MMU& mmu);
    uint16_t fetchWord(MMU& mmu);
    void     push(uint16_t val, MMU& mmu);
    uint16_t pop(MMU& mmu);
};
