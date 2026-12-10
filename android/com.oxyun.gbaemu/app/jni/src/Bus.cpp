#include "Bus.hpp"
#include "Ppu.hpp"

#include <cstring>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

void Bus::reset() {
    bios_.fill(0);
    ewram_.fill(0);
    iwram_.fill(0);
    io_.fill(0);
    palram_.fill(0);
    vram_.fill(0);
    oam_.fill(0);
    rom_.clear();
    keyMask_ = 0xffff;
}

bool Bus::loadRom(const std::string& path) {
#ifdef _WIN32
    const int wideLength = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (wideLength <= 0) {
        return false;
    }
    std::wstring widePath(static_cast<std::size_t>(wideLength), L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1,
                            widePath.data(), wideLength) == 0) {
        return false;
    }
    if (!widePath.empty() && widePath.back() == L'\0') {
        widePath.pop_back();
    }
    FILE* file = _wfopen(widePath.c_str(), L"rb");
    if (!file) {
        return false;
    }
    if (std::fseek(file, 0, SEEK_END) != 0) {
        std::fclose(file);
        return false;
    }
    const long size = std::ftell(file);
    if (size <= 0) {
        std::fclose(file);
        return false;
    }
    if (std::fseek(file, 0, SEEK_SET) != 0) {
        std::fclose(file);
        return false;
    }
    rom_.resize(static_cast<std::size_t>(size));
    const std::size_t bytesRead =
        std::fread(rom_.data(), 1, rom_.size(), file);
    std::fclose(file);
    return bytesRead == rom_.size();
#else
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return false;
    }

    const std::streamsize size = file.tellg();
    if (size <= 0) {
        return false;
    }

    rom_.resize(static_cast<std::size_t>(size));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(rom_.data()), size);
    return file.good();
#endif
}

void Bus::setKeyMask(u16 mask) {
    keyMask_ = mask;
}

u8 Bus::read8(u32 address) const {
    address &= 0x0fffffffu;
    if (address < bios_.size()) return bios_[address];
    if (address >= 0x02000000 && address < 0x02040000) return ewram_[address - 0x02000000];
    if (address >= 0x03000000 && address < 0x03008000) return iwram_[address - 0x03000000];
    if (address >= 0x04000000 && address < 0x04000400) {
        const u32 offset = address - 0x04000000;
        if (offset == 0x130) return static_cast<u8>(keyMask_);
        if (offset == 0x131) return static_cast<u8>(keyMask_ >> 8);
        return io_[offset];
    }
    if (address >= 0x05000000 && address < 0x05000400) return palram_[address - 0x05000000];
    if (address >= 0x06000000 && address < 0x06018000) return vram_[address - 0x06000000];
    if (address >= 0x07000000 && address < 0x07000400) return oam_[address - 0x07000000];
    if (address >= 0x08000000 && address < 0x0a000000) {
        const u32 offset = address - 0x08000000;
        if (rom_.empty()) return 0;
        return rom_[offset % rom_.size()];
    }
    return 0;
}

u16 Bus::read16(u32 address) const {
    address &= ~1u;
    u16 value = read8(address);
    value |= static_cast<u16>(read8(address + 1)) << 8;
    return value;
}

u32 Bus::read32(u32 address) const {
    address &= ~3u;
    u32 value = read16(address);
    value |= static_cast<u32>(read16(address + 2)) << 16;
    return value;
}

void Bus::write8(u32 address, u8 value) {
    address &= 0x0fffffffu;
    if (address >= 0x02000000 && address < 0x02040000) ewram_[address - 0x02000000] = value;
    else if (address >= 0x03000000 && address < 0x03008000) iwram_[address - 0x03000000] = value;
    else if (address >= 0x04000000 && address < 0x04000400) {
        const u32 offset = address - 0x04000000;
        io_[offset] = value;
        if (ppu) ppu->writeIo(offset, value, 1);
    } else if (address >= 0x05000000 && address < 0x05000400) palram_[address - 0x05000000] = value;
    else if (address >= 0x06000000 && address < 0x06018000) vram_[address - 0x06000000] = value;
    else if (address >= 0x07000000 && address < 0x07000400) oam_[address - 0x07000000] = value;
}

void Bus::write16(u32 address, u16 value) {
    address &= ~1u;
    write8(address, static_cast<u8>(value));
    write8(address + 1, static_cast<u8>(value >> 8));
}

void Bus::write32(u32 address, u32 value) {
    address &= ~3u;
    write16(address, static_cast<u16>(value));
    write16(address + 2, static_cast<u16>(value >> 16));
}

void Bus::setIo16(u32 address, u16 value) {
    address &= 0x3ffu;
    io_[address] = static_cast<u8>(value);
    io_[address + 1u] = static_cast<u8>(value >> 8);
}
