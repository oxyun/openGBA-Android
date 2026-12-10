#pragma once

#include "Arm7tdmi.hpp"
#include "Bus.hpp"
#include "Ppu.hpp"

#include <string>

class Gba {
public:
    void reset();
    bool loadRom(const std::string& path);
    void setKeyMask(u16 mask);
    void runFrame();

    const u32* frameRgb() const { return ppu_.frameRgb(); }
    bool frameReady() const { return ppu_.frameReady(); }
    void clearFrameReady() { ppu_.clearFrameReady(); }

private:
    Bus bus_;
    Ppu ppu_;
    Arm7tdmi cpu_;
};
