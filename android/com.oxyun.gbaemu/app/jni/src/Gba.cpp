#include "Gba.hpp"

#include <algorithm>
#include <cctype>

void Gba::reset() {
    bus_.reset();
    ppu_.reset();
    ppu_.attach(&bus_);
    bus_.ppu = &ppu_;
    cpu_.reset();
}

bool Gba::loadRom(const std::string& path) {
    const std::string extension = [&]() {
        const auto dot = path.find_last_of('.');
        if (dot == std::string::npos) return std::string();
        std::string value = path.substr(dot);
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }();
    if (extension != ".gba") {
        return false;
    }
    if (!bus_.loadRom(path)) {
        return false;
    }
    const auto& rom = bus_.rom();
    if (rom.size() < 0xc0) {
        return false;
    }
    cpu_.reset();
    cpu_.setPcForRom();
    return true;
}

void Gba::setKeyMask(u16 mask) {
    bus_.setKeyMask(mask);
}

void Gba::runFrame() {
    u32 cycles = 0;
    while (cycles < 280896u) {
        u32 instructionCycles = cpu_.step(bus_);
        cycles += instructionCycles;
        ppu_.step(instructionCycles);
    }
}
