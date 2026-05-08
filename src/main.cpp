#include <SDL2/SDL.h>
#include <iostream>
#include "cpu.hpp"
#include "mmu.hpp"
#include "ppu.hpp"
#include "timer.hpp"
#include "joypad.hpp"
#include "apu.hpp"
#include "cartridge.hpp"
#include "display.hpp"

// Game Boy runs at 4.194304 MHz
// 70224 T-cycles per frame (154 scanlines x 456 T-cycles)
constexpr int CYCLES_PER_FRAME = 70224;

static void handleInput(SDL_Keycode key, bool pressed, Joypad& joypad) {
    switch (key) {
        case SDLK_RIGHT:  pressed ? joypad.press(GBButton::Right)  : joypad.release(GBButton::Right);  break;
        case SDLK_LEFT:   pressed ? joypad.press(GBButton::Left)   : joypad.release(GBButton::Left);   break;
        case SDLK_UP:     pressed ? joypad.press(GBButton::Up)     : joypad.release(GBButton::Up);     break;
        case SDLK_DOWN:   pressed ? joypad.press(GBButton::Down)   : joypad.release(GBButton::Down);   break;
        case SDLK_z:      pressed ? joypad.press(GBButton::A)      : joypad.release(GBButton::A);      break;
        case SDLK_x:      pressed ? joypad.press(GBButton::B)      : joypad.release(GBButton::B);      break;
        case SDLK_RETURN: pressed ? joypad.press(GBButton::Start)  : joypad.release(GBButton::Start);  break;
        case SDLK_RSHIFT: pressed ? joypad.press(GBButton::Select) : joypad.release(GBButton::Select); break;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: gb-emu <rom_path>\n";
        return 1;
    }

    Cartridge cartridge;
    if (!cartridge.load(argv[1])) {
        std::cerr << "Failed to load ROM: " << argv[1] << '\n';
        return 1;
    }
    std::cout << "Loaded: " << cartridge.title << '\n';

    CPU     cpu;
    MMU     mmu;
    PPU     ppu;
    Timer   timer;
    Joypad  joypad;
    APU     apu;
    Display display;

    cpu.initialize();
    mmu.initialize();
    ppu.initialize();
    timer.initialize();
    joypad.initialize();
    apu.initialize();
    mmu.connectComponents(&ppu, &timer, &joypad, &apu, &cartridge);

    if (!display.init(cartridge.title.c_str())) {
        std::cerr << "Failed to init display\n";
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {
        int frameCycles = 0;

        while (frameCycles < CYCLES_PER_FRAME) {
            int tCycles = cpu.step(mmu);
            ppu.step(tCycles, mmu);
            timer.step(tCycles, mmu);
            apu.step(tCycles);
            frameCycles += tCycles;
        }

        if (ppu.frameReady) {
            display.render(ppu.framebuffer.data());
            ppu.frameReady = false;
        }

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN) handleInput(event.key.keysym.sym, true,  joypad);
            if (event.type == SDL_KEYUP)   handleInput(event.key.keysym.sym, false, joypad);
        }
    }

    return 0;
}
