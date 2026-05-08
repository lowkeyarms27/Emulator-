#pragma once
#include <cstdint>

// Interrupt vector addresses
constexpr uint16_t VEC_VBLANK = 0x0040;
constexpr uint16_t VEC_STAT   = 0x0048;
constexpr uint16_t VEC_TIMER  = 0x0050;
constexpr uint16_t VEC_SERIAL = 0x0058;
constexpr uint16_t VEC_JOYPAD = 0x0060;
