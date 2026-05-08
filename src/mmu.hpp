#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>

class PPU;
class Timer;
class Joypad;
class APU;
class Cartridge;

// Interrupt flags
constexpr uint8_t INT_VBLANK  = 0x01;
constexpr uint8_t INT_STAT    = 0x02;
constexpr uint8_t INT_TIMER   = 0x04;
constexpr uint8_t INT_SERIAL  = 0x08;
constexpr uint8_t INT_JOYPAD  = 0x10;

// Game Boy memory map
// 0x0000-0x7FFF  Cartridge ROM
// 0x8000-0x9FFF  VRAM
// 0xA000-0xBFFF  External RAM
// 0xC000-0xDFFF  Work RAM
// 0xE000-0xFDFF  Echo RAM
// 0xFE00-0xFE9F  OAM
// 0xFF00-0xFF7F  I/O Registers
// 0xFF80-0xFFFE  HRAM
// 0xFFFF         Interrupt Enable

class MMU {
public:
    PPU*       ppu{};
    Timer*     timer{};
    Joypad*    joypad{};
    APU*       apu{};
    Cartridge* cartridge{};

    uint8_t ie{};   // 0xFFFF interrupt enable
    uint8_t ifl{}; // 0xFF0F interrupt flags

    void initialize();
    void connectComponents(PPU* p, Timer* t, Joypad* j, APU* a, Cartridge* c);

    uint8_t  read(uint16_t addr) const;
    void     write(uint16_t addr, uint8_t val);
    uint16_t read16(uint16_t addr) const;
    void     write16(uint16_t addr, uint16_t val);

    void requestInterrupt(uint8_t flag) { ifl |= flag; }

private:
    std::array<uint8_t, 0x2000> wram{};  // 0xC000-0xDFFF
    std::array<uint8_t, 0x007F> hram{};  // 0xFF80-0xFFFE
};
