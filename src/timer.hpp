#pragma once
#include <cstdint>

class MMU;

class Timer {
public:
    uint8_t div{};   // 0xFF03 — upper byte of internal counter
    uint8_t tima{};  // 0xFF05 — timer counter
    uint8_t tma{};   // 0xFF06 — timer modulo
    uint8_t tac{};   // 0xFF07 — timer control

    void initialize();
    void step(int tCycles, MMU& mmu);

private:
    uint16_t internalCounter{};
    int      lastBit{};
};
