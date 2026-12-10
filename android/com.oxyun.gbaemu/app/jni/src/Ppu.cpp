#include "Ppu.hpp"
#include "Bus.hpp"

void Ppu::reset() {
    cycles_ = 0;
    vcount_ = 0;
    frameReady_ = false;
    frame_.fill(0xff101010u);
}

void Ppu::attach(Bus* bus) {
    bus_ = bus;
}

u16 Ppu::readReg16(u32 offset) const {
    if (!bus_) return 0;
    return bus_->read16(0x04000000u + offset);
}

void Ppu::writeIo(u32 address, u32 value, u32 size) {
    (void)address;
    (void)value;
    (void)size;
}

void Ppu::renderLine() {
    const u16 dispcnt = readReg16(0);
    const u32 mode = dispcnt & 7u;

    for (u32 x = 0; x < 240; ++x) {
        u32 color = 0xff101010u;

        if (mode == 3) {
            const u32 index = (static_cast<u32>(vcount_) * 240u + x) * 2u;
            u16 rgb = 0;
            if (bus_) rgb = bus_->read16(0x06000000u + index);
            u32 r = (rgb & 31u) * 255u / 31u;
            u32 g = ((rgb >> 5) & 31u) * 255u / 31u;
            u32 b = ((rgb >> 10) & 31u) * 255u / 31u;
            color = 0xff000000u | (b << 16) | (g << 8) | r;
        } else if (mode == 4) {
            const u32 page = (dispcnt & (1u << 4)) ? 0xA000u : 0u;
            u8 paletteIndex = bus_ ? bus_->read8(0x06000000u + page + vcount_ * 240u + x) : 0;
            u16 rgb = bus_ ? bus_->read16(0x05000000u + paletteIndex * 2u) : 0;
            u32 r = (rgb & 31u) * 255u / 31u;
            u32 g = ((rgb >> 5) & 31u) * 255u / 31u;
            u32 b = ((rgb >> 10) & 31u) * 255u / 31u;
            color = 0xff000000u | (b << 16) | (g << 8) | r;
        } else if (mode == 5) {
            if (vcount_ < 128 && x < 160) {
                const u32 page = (dispcnt & (1u << 4)) ? 0xA000u : 0u;
                u16 rgb = bus_ ? bus_->read16(0x06000000u + page + (vcount_ * 160u + x) * 2u) : 0;
                u32 r = (rgb & 31u) * 255u / 31u;
                u32 g = ((rgb >> 5) & 31u) * 255u / 31u;
                u32 b = ((rgb >> 10) & 31u) * 255u / 31u;
                color = 0xff000000u | (b << 16) | (g << 8) | r;
            }
        } else if (mode <= 2) {
            const u16 bg0cnt = readReg16(8);
            const u32 screenBase = 0x06000000u + ((bg0cnt >> 8) & 31u) * 0x800u;
            const u32 charBase = 0x06000000u + ((bg0cnt >> 2) & 3u) * 0x4000u;
            u32 tileX = x / 8u;
            u32 tileY = vcount_ / 8u;
            u32 screenEntry = bus_ ? bus_->read16(screenBase + (tileY * 32u + tileX) * 2u) : 0;
            u32 tile = screenEntry & 1023u;
            u32 subX = x & 7u;
            u32 subY = vcount_ & 7u;
            u32 pixel = bus_ ? bus_->read8(charBase + tile * 32u + subY * 4u + subX / 2u) : 0;
            if (subX & 1u) pixel >>= 4;
            pixel &= 15u;
            u16 rgb = bus_ ? bus_->read16(0x05000000u + pixel * 2u) : 0;
            u32 r = (rgb & 31u) * 255u / 31u;
            u32 g = ((rgb >> 5) & 31u) * 255u / 31u;
            u32 b = ((rgb >> 10) & 31u) * 255u / 31u;
            color = 0xff000000u | (b << 16) | (g << 8) | r;
        }

        frame_[static_cast<std::size_t>(vcount_) * 240u + x] = color;
    }
}

void Ppu::step(u32 cycles) {
    cycles_ += cycles;
    while (cycles_ >= 1232u) {
        cycles_ -= 1232u;
        if (vcount_ < 160u) {
            renderLine();
        }

        ++vcount_;
        if (bus_) bus_->setIo16(0x6u, vcount_);
        if (vcount_ == 160u) {
            frameReady_ = true;
        } else if (vcount_ >= 228u) {
            vcount_ = 0;
        }
    }
}
