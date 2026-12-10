#pragma once

#include "Types.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

class Ppu;

class Bus {
public:
    void reset();
    bool loadRom(const std::string& path);
    void setKeyMask(u16 mask);

    u8 read8(u32 address) const;
    u16 read16(u32 address) const;
    u32 read32(u32 address) const;
    void write8(u32 address, u8 value);
    void write16(u32 address, u16 value);
    void write32(u32 address, u32 value);
    void setIo16(u32 address, u16 value);

    Ppu* ppu = nullptr;
    const std::vector<u8>& rom() const { return rom_; }

private:
    std::array<u8, 16 * 1024> bios_{};
    std::array<u8, 0x40000> ewram_{};
    std::array<u8, 0x8000> iwram_{};
    std::array<u8, 0x400> io_{};
    std::array<u8, 0x400> palram_{};
    std::array<u8, 0x18000> vram_{};
    std::array<u8, 0x400> oam_{};
    std::vector<u8> rom_;
    u16 keyMask_ = 0xffff;
};
