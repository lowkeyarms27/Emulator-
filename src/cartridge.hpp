#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum class MBCType { ROM_ONLY, MBC1, MBC2, MBC3, MBC5, UNKNOWN };

class Cartridge {
public:
    std::string title{};
    MBCType     mbcType{};
    bool        hasBattery{};
    bool        hasRAM{};

    bool load(const std::string& path);

    uint8_t read(uint16_t addr) const;
    void    write(uint16_t addr, uint8_t val);

    uint8_t readRAM(uint16_t addr) const;
    void    writeRAM(uint16_t addr, uint8_t val);

private:
    std::vector<uint8_t> rom{};
    std::vector<uint8_t> ram{};

    // MBC state
    int     romBank{1};
    int     ramBank{0};
    bool    ramEnabled{};
    bool    bankingMode{};

    MBCType detectMBC(uint8_t code) const;
    void    parsHeader();

    uint8_t readMBC1(uint16_t addr) const;
    void    writeMBC1(uint16_t addr, uint8_t val);

    uint8_t readMBC3(uint16_t addr) const;
    void    writeMBC3(uint16_t addr, uint8_t val);

    uint8_t readMBC5(uint16_t addr) const;
    void    writeMBC5(uint16_t addr, uint8_t val);

    // MBC5 needs 9-bit ROM bank
    int romBankHi{0};
};
