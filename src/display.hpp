#pragma once
#include <SDL2/SDL.h>
#include <cstdint>

constexpr int GB_SCALE = 4; // 640x576 window

class Display {
public:
    Display() = default;
    ~Display();

    bool init(const char* title);
    void render(const uint32_t* framebuffer);
    void destroy();

private:
    SDL_Window*   window{};
    SDL_Renderer* renderer{};
    SDL_Texture*  texture{};
};
