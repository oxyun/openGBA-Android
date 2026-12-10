#pragma once

#include "Types.hpp"

#include <array>

class Bus;

class Arm7tdmi {
public:
    void reset();
    void setPcForRom();
    void setEntry(u32 address, bool thumb);
    u32 step(Bus& bus);

    const std::array<u32, 16>& registers() const { return registers_; }
    u32 cpsr() const { return cpsr_; }

private:
    u32 armStep(Bus& bus);
    u32 thumbStep(Bus& bus);

    std::array<u32, 16> registers_{};
    u32 cpsr_ = 0;
};
