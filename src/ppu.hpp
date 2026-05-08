#pragma once
#include <cstdint>
#include <array>

class MMU;

constexpr int GB_SCREEN_W = 160;
constexpr int GB_SCREEN_H = 144;

// PPU modes
enum class PPUMode : uint8_t {
    HBlank        = 0,
    VBlank        = 1,
    OAMSearch     = 2,
    PixelTransfer = 3
};

// PPU timing (T-cycles per scanline = 456)
constexpr int CYCLES_OAM_SEARCH     = 80;
constexpr int CYCLES_PIXEL_TRANSFER = 172;
constexpr int CYCLES_HBLANK         = 204;
constexpr int CYCLES_SCANLINE       = 456;
constexpr int SCANLINES_VISIBLE     = 144;
constexpr int SCANLINES_VBLANK      = 10;
constexpr int SCANLINES_TOTAL       = 154;

class PPU {
public:
    // LCD registers (mapped to I/O)
    uint8_t lcdc{};  // 0xFF40 LCD control
    uint8_t stat{};  // 0xFF41 LCD status
    uint8_t scy{};   // 0xFF42 scroll Y
    uint8_t scx{};   // 0xFF43 scroll X
    uint8_t ly{};    // 0xFF44 current scanline
    uint8_t lyc{};   // 0xFF45 LY compare
    uint8_t bgp{};   // 0xFF47 BG palette
    uint8_t obp0{};  // 0xFF48 OBJ palette 0
    uint8_t obp1{};  // 0xFF49 OBJ palette 1
    uint8_t wy{};    // 0xFF4A window Y
    uint8_t wx{};    // 0xFF4B window X

    std::array<uint8_t, 0x2000> vram{};  // 0x8000-0x9FFF
    std::array<uint8_t, 0xA0>   oam{};   // 0xFE00-0xFE9F

    // framebuffer — RGBA8888
    std::array<uint32_t, GB_SCREEN_W * GB_SCREEN_H> framebuffer{};
    bool frameReady{};

    void initialize();
    void step(int tCycles, MMU& mmu);

    uint8_t readVRAM(uint16_t addr) const  { return vram[addr & 0x1FFF]; }
    void    writeVRAM(uint16_t addr, uint8_t v) { vram[addr & 0x1FFF] = v; }
    uint8_t readOAM(uint16_t addr)  const  { return oam[addr & 0xFF]; }
    void    writeOAM(uint16_t addr, uint8_t v)  { oam[addr & 0xFF] = v; }

private:
    PPUMode mode{PPUMode::OAMSearch};
    int     modeCycles{};
    int     windowLine{};          // window's own internal line counter
    uint8_t bgPixels[GB_SCREEN_W]{}; // BG color indices for sprite priority

    void renderScanline();
    void renderBackground();
    void renderWindow();
    void renderSprites();
    uint8_t getColor(uint8_t palette, uint8_t colorId) const;
};
