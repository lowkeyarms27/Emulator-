#include "joypad.hpp"

void Joypad::initialize() {
    buttons = 0xFF;
    select  = 0xFF;
}

void Joypad::press(GBButton btn) {
    buttons &= ~(1 << static_cast<uint8_t>(btn));
}

void Joypad::release(GBButton btn) {
    buttons |= (1 << static_cast<uint8_t>(btn));
}

uint8_t Joypad::read() const {
    uint8_t result = select | 0xCF;
    if (!(select & 0x10)) result &= (buttons >> 4) | 0xF0; // d-pad
    if (!(select & 0x20)) result &= (buttons & 0x0F) | 0xF0; // buttons
    return result;
}

void Joypad::write(uint8_t val) {
    select = val & 0x30;
}
