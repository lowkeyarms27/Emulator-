#include "ppu.hpp"
#include "mmu.hpp"
#include <algorithm>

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
    ly         = 0;
    windowLine = 0;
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
                    ly         = 0;
                    windowLine = 0;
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
        bgPixels[x]         = colorId;
        uint8_t  color      = getColor(bgp, colorId);
        framebuffer[ly * GB_SCREEN_W + x] = PALETTE[color];
    }
}

void PPU::renderWindow() {
    if (!(lcdc & 0x20)) return;
    if (ly < wy) return;
    int wx7 = (int)wx - 7;
    if (wx7 >= GB_SCREEN_W) return;

    uint16_t tileMap  = (lcdc & 0x40) ? 0x9C00 : 0x9800;
    uint16_t tileData = (lcdc & 0x10) ? 0x8000 : 0x8800;
    bool     signed_  = !(lcdc & 0x10);

    uint8_t tileRow = windowLine / 8;
    bool    drew    = false;

    for (int x = (wx7 < 0 ? 0 : wx7); x < GB_SCREEN_W; ++x) {
        int     winX      = x - wx7;
        uint8_t tileCol   = (uint8_t)(winX / 8);
        uint16_t tileAddr = tileMap + tileRow * 32 + tileCol;
        int16_t tileIndex = signed_ ? (int8_t)vram[tileAddr & 0x1FFF] : vram[tileAddr & 0x1FFF];
        uint16_t tileBase = signed_ ? (0x9000 + tileIndex * 16) : (tileData + tileIndex * 16);
        uint8_t line      = (windowLine % 8) * 2;
        uint8_t lo        = vram[(tileBase + line) & 0x1FFF];
        uint8_t hi        = vram[(tileBase + line + 1) & 0x1FFF];
        uint8_t bit       = 7 - (winX % 8);
        uint8_t colorId   = ((hi >> bit) & 1) << 1 | ((lo >> bit) & 1);
        bgPixels[x]       = colorId;
        uint8_t color     = getColor(bgp, colorId);
        framebuffer[ly * GB_SCREEN_W + x] = PALETTE[color];
        drew = true;
    }
    if (drew) ++windowLine;
}

void PPU::renderSprites() {
    if (!(lcdc & 0x02)) return;

    int spriteH = (lcdc & 0x04) ? 16 : 8;

    struct Sprite { int oamIdx, x, y, tile, attr; };
    Sprite sprites[10];
    int count = 0;

    for (int i = 0; i < 40 && count < 10; ++i) {
        int y    = (int)oam[i * 4 + 0] - 16;
        int x    = (int)oam[i * 4 + 1] - 8;
        int tile = oam[i * 4 + 2];
        int attr = oam[i * 4 + 3];
        if ((int)ly >= y && (int)ly < y + spriteH) {
            sprites[count++] = {i, x, y, tile, attr};
        }
    }

    // Draw in reverse OAM order so lower index wins on overlap
    for (int s = count - 1; s >= 0; --s) {
        auto& sp = sprites[s];

        int spriteLine = (int)ly - sp.y;
        if (sp.attr & 0x40) spriteLine = spriteH - 1 - spriteLine; // Y-flip

        // For 8x16 sprites bit 0 of tile index is ignored
        int tileIdx = (spriteH == 16) ? (sp.tile & 0xFE) : sp.tile;
        if (spriteH == 16 && spriteLine >= 8) { tileIdx |= 1; spriteLine -= 8; }

        uint16_t tileBase = 0x8000 + tileIdx * 16;
        uint8_t lo = vram[(tileBase + spriteLine * 2)     & 0x1FFF];
        uint8_t hi = vram[(tileBase + spriteLine * 2 + 1) & 0x1FFF];

        uint8_t palette = (sp.attr & 0x10) ? obp1 : obp0;

        for (int px = 0; px < 8; ++px) {
            int screenX = sp.x + px;
            if (screenX < 0 || screenX >= GB_SCREEN_W) continue;

            int     bit     = (sp.attr & 0x20) ? px : (7 - px); // X-flip
            uint8_t colorId = ((hi >> bit) & 1) << 1 | ((lo >> bit) & 1);
            if (colorId == 0) continue; // transparent

            // BG priority: sprite hidden behind BG colors 1-3
            if ((sp.attr & 0x80) && bgPixels[screenX] != 0) continue;

            uint8_t color = getColor(palette, colorId);
            framebuffer[ly * GB_SCREEN_W + screenX] = PALETTE[color];
        }
    }
}
