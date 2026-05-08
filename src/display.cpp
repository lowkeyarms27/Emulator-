#include "display.hpp"
#include "ppu.hpp"

Display::~Display() { destroy(); }

bool Display::init(const char* title) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;

    window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        GB_SCREEN_W * GB_SCALE, GB_SCREEN_H * GB_SCALE,
        SDL_WINDOW_SHOWN
    );
    if (!window) return false;

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) return false;

    texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        GB_SCREEN_W, GB_SCREEN_H
    );
    return texture != nullptr;
}

void Display::render(const uint32_t* framebuffer) {
    SDL_UpdateTexture(texture, nullptr, framebuffer, GB_SCREEN_W * sizeof(uint32_t));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

void Display::destroy() {
    if (texture)  SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window)   SDL_DestroyWindow(window);
    texture  = nullptr;
    renderer = nullptr;
    window   = nullptr;
    SDL_Quit();
}
