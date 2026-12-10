#pragma once

#include "Types.hpp"

#include <array>

class Bus;

class Ppu {
public:
    void reset();
    void attach(Bus* bus);
    void step(u32 cycles);
    void writeIo(u32 address, u32 value, u32 size);

    u16 vcount() const { return vcount_; }
    bool frameReady() const { return frameReady_; }
    void clearFrameReady() { frameReady_ = false; }
    const u32* frameRgb() const { return frame_.data(); }

private:
    void renderLine();
    u16 readReg16(u32 offset) const;

    Bus* bus_ = nullptr;
    u32 cycles_ = 0;
    u16 vcount_ = 0;
    bool frameReady_ = false;
    std::array<u32, 240 * 160> frame_{};
};
