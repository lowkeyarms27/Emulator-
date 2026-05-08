#include "cartridge.hpp"
#include <fstream>
#include <cstring>

bool Cartridge::load(const std::string& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;

    auto size = f.tellg();
    if (size < 0x150) return false;

    rom.resize(size);
    f.seekg(0);
    f.read(reinterpret_cast<char*>(rom.data()), size);
    if (!f) return false;

    parsHeader();
    return true;
}

void Cartridge::parsHeader() {
    // Title at 0x134-0x143
    title = std::string(reinterpret_cast<char*>(&rom[0x134]), 16);
    title = title.substr(0, title.find('\0'));

    mbcType     = detectMBC(rom[0x147]);
    hasBattery  = (rom[0x147] == 0x03 || rom[0x147] == 0x06 ||
                   rom[0x147] == 0x09 || rom[0x147] == 0x0F ||
                   rom[0x147] == 0x10 || rom[0x147] == 0x13);

    uint8_t ramCode = rom[0x149];
    uint32_t ramSizes[] = {0, 0, 8192, 32768, 131072, 65536};
    uint32_t ramSize = (ramCode < 6) ? ramSizes[ramCode] : 0;
    if (ramSize) ram.resize(ramSize, 0xFF);
}

MBCType Cartridge::detectMBC(uint8_t code) const {
    if (code == 0x00) return MBCType::ROM_ONLY;
    if (code <= 0x03) return MBCType::MBC1;
    if (code <= 0x06) return MBCType::MBC2;
    if (code <= 0x13) return MBCType::MBC3;
    if (code <= 0x1E) return MBCType::MBC5;
    return MBCType::UNKNOWN;
}

uint8_t Cartridge::read(uint16_t addr) const {
    switch (mbcType) {
        case MBCType::ROM_ONLY: return (addr < rom.size()) ? rom[addr] : 0xFF;
        case MBCType::MBC1:     return readMBC1(addr);
        case MBCType::MBC3:     return readMBC3(addr);
        case MBCType::MBC5:     return readMBC5(addr);
        default:                return (addr < rom.size()) ? rom[addr] : 0xFF;
    }
}

void Cartridge::write(uint16_t addr, uint8_t val) {
    switch (mbcType) {
        case MBCType::ROM_ONLY: return;
        case MBCType::MBC1:     writeMBC1(addr, val); return;
        case MBCType::MBC3:     writeMBC3(addr, val); return;
        case MBCType::MBC5:     writeMBC5(addr, val); return;
        default: return;
    }
}

uint8_t Cartridge::readRAM(uint16_t addr) const {
    if (!ramEnabled || ram.empty()) return 0xFF;
    return ram[(ramBank * 0x2000) + (addr & 0x1FFF)];
}

void Cartridge::writeRAM(uint16_t addr, uint8_t val) {
    if (!ramEnabled || ram.empty()) return;
    ram[(ramBank * 0x2000) + (addr & 0x1FFF)] = val;
}

uint8_t Cartridge::readMBC1(uint16_t addr) const {
    if (addr < 0x4000) return rom[addr];
    uint32_t offset = romBank * 0x4000 + (addr & 0x3FFF);
    return (offset < rom.size()) ? rom[offset] : 0xFF;
}

void Cartridge::writeMBC1(uint16_t addr, uint8_t val) {
    if (addr < 0x2000) {
        ramEnabled = (val & 0x0F) == 0x0A;
    } else if (addr < 0x4000) {
        romBank = (val & 0x1F) ? (val & 0x1F) : 1;
    } else if (addr < 0x6000) {
        if (bankingMode) ramBank = val & 0x03;
        else romBank = (romBank & 0x1F) | ((val & 0x03) << 5);
    } else {
        bankingMode = val & 0x01;
    }
}

// ---- MBC3 ----
uint8_t Cartridge::readMBC3(uint16_t addr) const {
    if (addr < 0x4000) return rom[addr];
    if (addr < 0x8000) {
        uint32_t offset = romBank * 0x4000 + (addr & 0x3FFF);
        return (offset < rom.size()) ? rom[offset] : 0xFF;
    }
    if (addr >= 0xA000 && addr < 0xC000) {
        if (!ramEnabled || ram.empty()) return 0xFF;
        uint32_t offset = ramBank * 0x2000 + (addr & 0x1FFF);
        return (offset < ram.size()) ? ram[offset] : 0xFF;
    }
    return 0xFF;
}

void Cartridge::writeMBC3(uint16_t addr, uint8_t val) {
    if (addr < 0x2000) {
        ramEnabled = (val & 0x0F) == 0x0A;
    } else if (addr < 0x4000) {
        romBank = (val & 0x7F) ? (val & 0x7F) : 1; // 7 bits, no zero
    } else if (addr < 0x6000) {
        if (val <= 0x03) ramBank = val; // RAM bank 0-3
        // 0x08-0x0C would select RTC registers — stub ignored
    }
    // 0x6000-0x7FFF: RTC latch — ignored
}

// ---- MBC5 ----
uint8_t Cartridge::readMBC5(uint16_t addr) const {
    if (addr < 0x4000) return rom[addr];
    if (addr < 0x8000) {
        uint32_t bank   = (romBankHi << 8) | romBank;
        uint32_t offset = bank * 0x4000 + (addr & 0x3FFF);
        return (offset < rom.size()) ? rom[offset] : 0xFF;
    }
    if (addr >= 0xA000 && addr < 0xC000) {
        if (!ramEnabled || ram.empty()) return 0xFF;
        uint32_t offset = ramBank * 0x2000 + (addr & 0x1FFF);
        return (offset < ram.size()) ? ram[offset] : 0xFF;
    }
    return 0xFF;
}

void Cartridge::writeMBC5(uint16_t addr, uint8_t val) {
    if (addr < 0x2000) {
        ramEnabled = (val & 0x0F) == 0x0A;
    } else if (addr < 0x3000) {
        romBank = val; // low 8 bits of ROM bank
    } else if (addr < 0x4000) {
        romBankHi = val & 0x01; // bit 8 of ROM bank
    } else if (addr < 0x6000) {
        ramBank = val & 0x0F;
    }
}
