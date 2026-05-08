#include "mmu.hpp"
#include "ppu.hpp"
#include "timer.hpp"
#include "joypad.hpp"
#include "apu.hpp"
#include "cartridge.hpp"

void MMU::initialize() {
    wram.fill(0);
    hram.fill(0);
    ie  = 0x00;
    ifl = 0xE1;
}

void MMU::connectComponents(PPU* p, Timer* t, Joypad* j, APU* a, Cartridge* c) {
    ppu = p; timer = t; joypad = j; apu = a; cartridge = c;
}

uint8_t MMU::read(uint16_t addr) const {
    if (addr < 0x8000) return cartridge ? cartridge->read(addr) : 0xFF;
    if (addr < 0xA000) return ppu ? ppu->readVRAM(addr) : 0xFF;
    if (addr < 0xC000) return cartridge ? cartridge->readRAM(addr) : 0xFF;
    if (addr < 0xE000) return wram[addr & 0x1FFF];
    if (addr < 0xFE00) return wram[addr & 0x1FFF]; // echo
    if (addr < 0xFEA0) return ppu ? ppu->readOAM(addr) : 0xFF;
    if (addr < 0xFF00) return 0xFF; // unusable
    if (addr < 0xFF80) {
        // I/O registers
        switch (addr) {
            case 0xFF00: return joypad ? joypad->read() : 0xFF;
            case 0xFF04: return timer ? timer->div : 0xFF;
            case 0xFF05: return timer ? timer->tima : 0xFF;
            case 0xFF06: return timer ? timer->tma : 0xFF;
            case 0xFF07: return timer ? timer->tac : 0xFF;
            case 0xFF0F: return ifl;
            case 0xFF40: return ppu ? ppu->lcdc : 0xFF;
            case 0xFF41: return ppu ? ppu->stat : 0xFF;
            case 0xFF42: return ppu ? ppu->scy : 0xFF;
            case 0xFF43: return ppu ? ppu->scx : 0xFF;
            case 0xFF44: return ppu ? ppu->ly : 0xFF;
            case 0xFF45: return ppu ? ppu->lyc : 0xFF;
            case 0xFF47: return ppu ? ppu->bgp : 0xFF;
            case 0xFF48: return ppu ? ppu->obp0 : 0xFF;
            case 0xFF49: return ppu ? ppu->obp1 : 0xFF;
            case 0xFF4A: return ppu ? ppu->wy : 0xFF;
            case 0xFF4B: return ppu ? ppu->wx : 0xFF;
            default:     return apu ? apu->read(addr) : 0xFF;
        }
    }
    if (addr < 0xFFFF) return hram[addr & 0x7F];
    return ie;
}

void MMU::write(uint16_t addr, uint8_t val) {
    if (addr < 0x8000) { if (cartridge) cartridge->write(addr, val); return; }
    if (addr < 0xA000) { if (ppu) ppu->writeVRAM(addr, val); return; }
    if (addr < 0xC000) { if (cartridge) cartridge->writeRAM(addr, val); return; }
    if (addr < 0xE000) { wram[addr & 0x1FFF] = val; return; }
    if (addr < 0xFE00) { wram[addr & 0x1FFF] = val; return; }
    if (addr < 0xFEA0) { if (ppu) ppu->writeOAM(addr, val); return; }
    if (addr < 0xFF00) return;
    if (addr < 0xFF80) {
        switch (addr) {
            case 0xFF00: if (joypad) joypad->write(val); return;
            case 0xFF04: if (timer)  timer->div = 0; return; // writing any value resets DIV
            case 0xFF05: if (timer)  timer->tima = val; return;
            case 0xFF06: if (timer)  timer->tma  = val; return;
            case 0xFF07: if (timer)  timer->tac  = val; return;
            case 0xFF0F: ifl = val; return;
            case 0xFF40: if (ppu) ppu->lcdc = val; return;
            case 0xFF41: if (ppu) ppu->stat = val; return;
            case 0xFF42: if (ppu) ppu->scy  = val; return;
            case 0xFF43: if (ppu) ppu->scx  = val; return;
            case 0xFF45: if (ppu) ppu->lyc  = val; return;
            case 0xFF47: if (ppu) ppu->bgp  = val; return;
            case 0xFF48: if (ppu) ppu->obp0 = val; return;
            case 0xFF49: if (ppu) ppu->obp1 = val; return;
            case 0xFF4A: if (ppu) ppu->wy   = val; return;
            case 0xFF4B: if (ppu) ppu->wx   = val; return;
            case 0xFF46: { // OAM DMA
                uint16_t src = (uint16_t)val << 8;
                for (int i = 0; i < 0xA0; ++i)
                    if (ppu) ppu->writeOAM(0xFE00 + i, read(src + i));
                return;
            }
            default:     if (apu) apu->write(addr, val); return;
        }
    }
    if (addr < 0xFFFF) { hram[addr & 0x7F] = val; return; }
    ie = val;
}

uint16_t MMU::read16(uint16_t addr) const {
    return read(addr) | (read(addr + 1) << 8);
}

void MMU::write16(uint16_t addr, uint16_t val) {
    write(addr, val & 0xFF);
    write(addr + 1, val >> 8);
}
