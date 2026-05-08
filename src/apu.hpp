#pragma once
#include <cstdint>
#include <SDL2/SDL.h>

class APU {
public:
    bool initialize();
    void step(int tCycles);
    void destroy();

    uint8_t read(uint16_t addr) const;
    void    write(uint16_t addr, uint8_t val);

private:
    SDL_AudioDeviceID deviceId{};
};
