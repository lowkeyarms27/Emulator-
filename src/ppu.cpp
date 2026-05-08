#include "ppu.hpp"
#include "mmu.hpp"

static constexpr uint32_t PALETTE[4] = {
    0xFFFFFFFF, // white
    0xAAAAAAFF, // light grey
    0x555555FF, // dark grey
    0x000000FF  // black
};

void PPU::initialize() {
    vram.fill(0);
    oam.fill(0);
    framebuffer.fill(0xFFFFFFFF);
    lcdc = 0x91;
    stat = 0x00;
    ly   = 0;
    mode = PPUMode::OAMSearch;
    modeCycles = 0;
    frameReady = false;
}

void PPU::step(int tCycles, MMU& mmu) {
    if (!(lcdc & 0x80)) return; // LCD off

    modeCycles += tCycles;

    switch (mode) {
        case PPUMode::OAMSearch:
            if (modeCycles >= CYCLES_OAM_SEARCH) {
                modeCycles -= CYCLES_OAM_SEARCH;
                mode = PPUMode::PixelTransfer;
            }
            break;

        case PPUMode::PixelTransfer:
            if (modeCycles >= CYCLES_PIXEL_TRANSFER) {
                modeCycles -= CYCLES_PIXEL_TRANSFER;
                renderScanline();
                mode = PPUMode::HBlank;
                if (stat & 0x08) mmu.requestInterrupt(INT_STAT);
            }
            break;

        case PPUMode::HBlank:
            if (modeCycles >= CYCLES_HBLANK) {
                modeCycles -= CYCLES_HBLANK;
                ++ly;
                if (ly == lyc && (stat & 0x40)) mmu.requestInterrupt(INT_STAT);

                if (ly == SCANLINES_VISIBLE) {
                    mode = PPUMode::VBlank;
                    frameReady = true;
                    mmu.requestInterrupt(INT_VBLANK);
                    if (stat & 0x10) mmu.requestInterrupt(INT_STAT);
                } else {
                    mode = PPUMode::OAMSearch;
                    if (stat & 0x20) mmu.requestInterrupt(INT_STAT);
                }
            }
            break;

        case PPUMode::VBlank:
            if (modeCycles >= CYCLES_SCANLINE) {
                modeCycles -= CYCLES_SCANLINE;
                ++ly;
                if (ly == lyc && (stat & 0x40)) mmu.requestInterrupt(INT_STAT);
                if (ly == SCANLINES_TOTAL) {
                    ly   = 0;
                    mode = PPUMode::OAMSearch;
                    if (stat & 0x20) mmu.requestInterrupt(INT_STAT);
                }
            }
            break;
    }

    stat = (stat & 0xF8) | (static_cast<uint8_t>(mode) & 0x03) | ((ly == lyc) ? 0x04 : 0x00);
}

uint8_t PPU::getColor(uint8_t palette, uint8_t colorId) const {
    return (palette >> (colorId * 2)) & 0x03;
}

void PPU::renderScanline() {
    if (lcdc & 0x01) renderBackground();
    if (lcdc & 0x20) renderWindow();
    if (lcdc & 0x02) renderSprites();
}

void PPU::renderBackground() {
    uint16_t tileMap  = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    uint16_t tileData = (lcdc & 0x10) ? 0x8000 : 0x8800;
    bool     signed_  = !(lcdc & 0x10);

    uint8_t scrolledY = ly + scy;
    uint8_t tileRow   = scrolledY / 8;

    for (int x = 0; x < GB_SCREEN_W; ++x) {
        uint8_t  scrolledX  = x + scx;
        uint8_t  tileCol    = scrolledX / 8;
        uint16_t tileAddr   = tileMap + tileRow * 32 + tileCol;
        int16_t  tileIndex  = signed_ ? (int8_t)vram[tileAddr & 0x1FFF] : vram[tileAddr & 0x1FFF];
        uint16_t tileBase   = signed_ ? (0x9000 + tileIndex * 16) : (tileData + tileIndex * 16);
        uint8_t  line       = (scrolledY % 8) * 2;
        uint8_t  lo         = vram[(tileBase + line) & 0x1FFF];
        uint8_t  hi         = vram[(tileBase + line + 1) & 0x1FFF];
        uint8_t  bit        = 7 - (scrolledX % 8);
        uint8_t  colorId    = ((hi >> bit) & 1) << 1 | ((lo >> bit) & 1);
        uint8_t  color      = getColor(bgp, colorId);
        framebuffer[ly * GB_SCREEN_W + x] = PALETTE[color];
    }
}

void PPU::renderWindow() {
    // TODO: agent implements window layer
}

void PPU::renderSprites() {
    // TODO: agent implements sprite rendering
}
