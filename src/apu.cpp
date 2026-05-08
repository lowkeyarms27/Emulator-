#include "apu.hpp"

bool APU::initialize() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    return true;
}

void APU::step(int tCycles) {
    (void)tCycles; // TODO: agent implements 4-channel APU
}

uint8_t APU::read(uint16_t addr) const {
    (void)addr;
    return 0xFF;
}

void APU::write(uint16_t addr, uint8_t val) {
    (void)addr; (void)val;
}

void APU::destroy() {
    if (deviceId) SDL_CloseAudioDevice(deviceId);
}
