#include "Arm7tdmi.hpp"
#include "Bus.hpp"

namespace {
constexpr u32 C_FLAG = 1u << 29;
constexpr u32 Z_FLAG = 1u << 30;
constexpr u32 N_FLAG = 1u << 31;
constexpr u32 T_FLAG = 1u << 5;

bool conditionPassed(u32 cpsr, u32 condition) {
    const bool n = (cpsr & N_FLAG) != 0;
    const bool z = (cpsr & Z_FLAG) != 0;
    const bool c = (cpsr & C_FLAG) != 0;
    switch (condition) {
        case 0: return z;
        case 1: return !z;
        case 2: return c;
        case 3: return !c;
        case 4: return n;
        case 5: return !n;
        case 6: return n == z;
        case 7: return n != z;
        case 8: return c && !z;
        case 9: return !c || z;
        case 10: return n == z;
        case 11: return n != z;
        case 12: return !z && (n == z);
        case 13: return z || (n != z);
        case 14: return true;
        default: return true;
    }
}
}

void Arm7tdmi::reset() {
    registers_.fill(0);
    cpsr_ = 0;
    registers_[13] = 0x03007f00u;
}

void Arm7tdmi::setPcForRom() {
    registers_[15] = 0x08000000u;
}

void Arm7tdmi::setEntry(u32 address, bool thumb) {
    registers_[15] = address & ~1u;
    cpsr_ = thumb ? (cpsr_ | T_FLAG) : (cpsr_ & ~T_FLAG);
}

u32 Arm7tdmi::step(Bus& bus) {
    return (cpsr_ & T_FLAG) ? thumbStep(bus) : armStep(bus);
}

u32 Arm7tdmi::armStep(Bus& bus) {
    u32 pc = registers_[15];
    u32 instruction = bus.read32(pc);
    registers_[15] = pc + 4u;

    u32 condition = instruction >> 28;
    if (condition == 0xfu) {
        return 1;
    }
    if (!conditionPassed(cpsr_, condition)) {
        return 1;
    }

    // Branch and branch with link.
    if ((instruction & 0x0e000000u) == 0x0a000000u) {
        if (instruction & 0x01000000u) registers_[14] = pc + 4u;
        i32 offset = static_cast<i32>((instruction & 0x00ffffffu) << 8) >> 6;
        registers_[15] = pc + 8u + static_cast<u32>(offset);
        return 3;
    }

    // BX.
    if ((instruction & 0x0ffffff0u) == 0x012fff10u) {
        u32 target = registers_[instruction & 15u];
        cpsr_ = (cpsr_ & ~T_FLAG) | ((target & 1u) ? T_FLAG : 0u);
        registers_[15] = target & ~1u;
        return 3;
    }

    // Multiply.
    if ((instruction & 0xfc000f0u) == 0x00000090u) {
        u32 rd = (instruction >> 16) & 15u;
        u32 rn = (instruction >> 12) & 15u;
        u32 rs = (instruction >> 8) & 15u;
        u32 rm = instruction & 15u;
        u32 value = registers_[rm] * registers_[rs];
        if (instruction & (1u << 21)) value += registers_[rn];
        registers_[rd] = value;
        return 2;
    }

    // Single and multiple data transfer.
    if ((instruction & 0x0c000000u) == 0x04000000u) {
        const bool load = (instruction & (1u << 20)) != 0;
        const bool byte = (instruction & (1u << 22)) != 0;
        const bool pre = (instruction & (1u << 24)) != 0;
        const bool add = (instruction & (1u << 23)) != 0;
        const bool writeback = (instruction & (1u << 21)) != 0;
        u32 rn = (instruction >> 16) & 15u;
        u32 rd = (instruction >> 12) & 15u;
        u32 offset = instruction & 0xfffu;
        if (instruction & (1u << 25)) {
            u32 rm = instruction & 15u;
            offset = registers_[rm];
        }
        u32 address = registers_[rn];
        if (pre) address = add ? address + offset : address - offset;
        if (load) {
            if (byte) registers_[rd] = bus.read8(address);
            else registers_[rd] = bus.read32(address);
        } else {
            u32 value = registers_[rd];
            if (rd == 15) value += 8u;
            if (byte) bus.write8(address, static_cast<u8>(value));
            else bus.write32(address, value);
        }
        if (writeback || !pre) registers_[rn] = add ? registers_[rn] + offset : registers_[rn] - offset;
        return 2;
    }

    if ((instruction & 0x0e000000u) == 0x08000000u) {
        const bool load = (instruction & (1u << 20)) != 0;
        const bool pre = (instruction & (1u << 24)) != 0;
        const bool add = (instruction & (1u << 23)) != 0;
        const bool writeback = (instruction & (1u << 21)) != 0;
        u32 rn = (instruction >> 16) & 15u;
        u32 address = registers_[rn];

        for (u32 i = 0; i < 16u; ++i) {
            if (instruction & (1u << i)) {
                if (pre) address = add ? address : address - 4u;
                if (load) registers_[i] = bus.read32(address);
                else bus.write32(address, registers_[i]);
                if (pre) address = add ? address + 4u : address;
            }
            if (!pre) address += 4u;
        }

        if (writeback) registers_[rn] = address;
        return 3;
    }

    // Halfword/signed data transfer.
    if ((instruction & 0xe0000090u) == 0x00000090u) {
        u32 rn = (instruction >> 16) & 15u;
        u32 rd = (instruction >> 12) & 15u;
        u32 address = registers_[rn];
        u32 offset = (instruction & 0xffu);
        if (instruction & (1u << 22)) {
            offset = ((instruction >> 4) & 0xf0u) | (instruction & 15u);
        } else {
            offset = registers_[instruction & 15u];
        }
        bool add = (instruction & (1u << 23)) != 0;
        bool pre = (instruction & (1u << 24)) != 0;
        bool writeback = (instruction & (1u << 21)) != 0;
        bool load = (instruction & (1u << 20)) != 0;
        if (pre) address = add ? address + offset : address - offset;
        if (load) registers_[rd] = bus.read16(address);
        else bus.write16(address, static_cast<u16>(registers_[rd]));
        if (writeback || !pre) registers_[rn] = add ? registers_[rn] + offset : registers_[rn] - offset;
        return 2;
    }

    // Data processing.
    if ((instruction & 0x0c000000u) == 0x00000000u) {
        u32 opcode = (instruction >> 21) & 15u;
        u32 rn = (instruction >> 16) & 15u;
        u32 rd = (instruction >> 12) & 15u;
        u32 operand;

        if (instruction & (1u << 25)) {
            operand = instruction & 0xffu;
            u32 rotate = (instruction >> 7) & 30u;
            operand = rotate ? (operand >> rotate) | (operand << (32u - rotate)) : operand;
        } else {
            operand = registers_[instruction & 15u];
            u32 shiftType = (instruction >> 5) & 3u;
            u32 shift = (instruction >> 7) & 31u;
            if (instruction & (1u << 4)) {
                shift = registers_[(instruction >> 8) & 15u] & 255u;
            }
            if (shiftType == 0) operand = shift ? operand << shift : operand;
            else if (shiftType == 1) operand = shift ? operand >> shift : 0u;
            else if (shiftType == 2) operand = shift ? static_cast<u32>(static_cast<i32>(operand) >> shift) : (operand & 0x80000000u ? 0xffffffffu : 0u);
            else operand = shift ? (operand >> shift) | (operand << (32u - shift)) : operand;
        }

        u32 result = 0;
        bool setFlags = (instruction & (1u << 20)) != 0;
        switch (opcode) {
            case 0: result = registers_[rn] & operand; break;
            case 1: result = registers_[rn] ^ operand; break;
            case 2: result = registers_[rn] - operand; break;
            case 3: result = operand - registers_[rn]; break;
            case 4: result = registers_[rn] + operand; break;
            case 5: result = registers_[rn] + operand + ((cpsr_ & C_FLAG) ? 1u : 0u); break;
            case 6: result = registers_[rn] - operand - ((cpsr_ & C_FLAG) ? 0u : 1u); break;
            case 7: result = operand - registers_[rn] - ((cpsr_ & C_FLAG) ? 0u : 1u); break;
            case 8: result = registers_[rn] & operand; setFlags = true; break;
            case 9: result = registers_[rn] ^ operand; setFlags = true; break;
            case 10: result = registers_[rn] - operand; setFlags = true; break;
            case 11: result = registers_[rn] + operand; setFlags = true; break;
            case 12: result = registers_[rn] | operand; break;
            case 13: result = operand; break;
            case 14: result = registers_[rn] & ~operand; break;
            case 15: result = ~operand; break;
        }
        if (opcode < 8 || opcode >= 12) registers_[rd] = result;
        if (setFlags) {
            cpsr_ &= ~(N_FLAG | Z_FLAG);
            if (result & 0x80000000u) cpsr_ |= N_FLAG;
            if (result == 0) cpsr_ |= Z_FLAG;
        }
        return 1;
    }

    return 1;
}

u32 Arm7tdmi::thumbStep(Bus& bus) {
    u32 pc = registers_[15];
    u16 instruction = bus.read16(pc);
    registers_[15] = pc + 2u;

    u32 op = instruction >> 13;
    if (op == 0) {
        u32 shiftType = (instruction >> 11) & 3u;
        u32 offset = (instruction >> 6) & 31u;
        u32 rs = (instruction >> 3) & 7u;
        u32 rd = instruction & 7u;
        u32 value = registers_[rs];
        if (shiftType == 0) value <<= offset;
        else if (shiftType == 1) value = offset ? value >> offset : 0u;
        else value = static_cast<u32>(static_cast<i32>(value) >> offset);
        registers_[rd] = value;
        cpsr_ &= ~(N_FLAG | Z_FLAG);
        if (value & 0x80000000u) cpsr_ |= N_FLAG;
        if (!value) cpsr_ |= Z_FLAG;
        return 1;
    }

    if ((instruction & 0xe000u) == 0x1800u) {
        bool immediate = (instruction & (1u << 10)) != 0;
        bool sub = (instruction & (1u << 9)) != 0;
        u32 rn = (instruction >> 6) & 7u;
        u32 rs = (instruction >> 3) & 7u;
        u32 rd = instruction & 7u;
        u32 operand = immediate ? rn : registers_[rn];
        u32 value = sub ? registers_[rs] - operand : registers_[rs] + operand;
        registers_[rd] = value;
        cpsr_ &= ~(N_FLAG | Z_FLAG);
        if (value & 0x80000000u) cpsr_ |= N_FLAG;
        if (!value) cpsr_ |= Z_FLAG;
        return 1;
    }

    if ((instruction & 0xe000u) == 0x2000u) {
        u32 rd = (instruction >> 8) & 7u;
        u32 operand = instruction & 0xffu;
        u32 format = (instruction >> 11) & 3u;
        u32 value = format == 0 ? operand : registers_[rd];
        if (format == 2) value = registers_[rd] + operand;
        if (format == 3) value = registers_[rd] - operand;
        if (format == 1) value = registers_[rd] - operand;
        if (format != 1) registers_[rd] = value;
        cpsr_ &= ~(N_FLAG | Z_FLAG);
        if (value & 0x80000000u) cpsr_ |= N_FLAG;
        if (!value) cpsr_ |= Z_FLAG;
        return 1;
    }

    if ((instruction & 0xfc00u) == 0x4000u) {
        u32 opcode = (instruction >> 6) & 15u;
        u32 rs = (instruction >> 3) & 7u;
        u32 rd = instruction & 7u;
        u32 value = registers_[rd];
        switch (opcode) {
            case 0: value &= registers_[rs]; break;
            case 1: value ^= registers_[rs]; break;
            case 2: value <<= (registers_[rs] & 255u); break;
            case 3: value >>= (registers_[rs] & 255u); break;
            case 4: value = static_cast<u32>(static_cast<i32>(value) >> (registers_[rs] & 255u)); break;
            case 7: value = ~value; break;
            case 8: value = value * registers_[rs]; break;
            case 12: value |= registers_[rs]; break;
            case 13: value ^= ~registers_[rs]; break;
            default: break;
        }
        registers_[rd] = value;
        cpsr_ &= ~(N_FLAG | Z_FLAG);
        if (value & 0x80000000u) cpsr_ |= N_FLAG;
        if (!value) cpsr_ |= Z_FLAG;
        return 1;
    }

    if ((instruction & 0xfc00u) == 0x4400u) {
        u32 rs = (instruction >> 3) & 15u;
        u32 rd = (instruction & 7u) | ((instruction & (1u << 7)) ? 8u : 0u);
        u32 opcode = (instruction >> 8) & 3u;
        if (opcode == 0) registers_[rd] += registers_[rs];
        else if (opcode == 1) registers_[rd] -= registers_[rs];
        else if (opcode == 2) registers_[rd] = registers_[rs];
        else {
            u32 target = registers_[rs];
            cpsr_ = (cpsr_ & ~T_FLAG) | ((target & 1u) ? T_FLAG : 0u);
            registers_[15] = target & ~1u;
            return 3;
        }
        if (rd == 15) registers_[15] &= ~1u;
        return 2;
    }

    if ((instruction & 0xf800u) == 0x4800u) {
        u32 rd = (instruction >> 8) & 7u;
        u32 offset = instruction & 0xffu;
        registers_[rd] = bus.read32((pc + 4u + offset * 4u) & ~3u);
        return 2;
    }

    if ((instruction & 0xf000u) == 0x8000u || (instruction & 0xe000u) == 0x6000u) {
        u32 rb = (instruction >> 3) & 7u;
        u32 ro = (instruction >> 6) & 7u;
        u32 rd = instruction & 7u;
        u32 base = registers_[rb] + registers_[ro];
        u32 offset = (instruction >> 6) & 31u;
        bool byte = (instruction & (1u << 12)) != 0;
        bool load = (instruction & (1u << 11)) != 0;
        if ((instruction & 0xf000u) == 0x8000u) {
            base = registers_[rb] + offset * 2u;
        } else if ((instruction & 0xe000u) == 0x6000u) {
            base = registers_[rb] + offset;
        }
        if (load) registers_[rd] = byte ? bus.read8(base) : bus.read16(base);
        else if (byte) bus.write8(base, static_cast<u8>(registers_[rd]));
        else bus.write16(base, static_cast<u16>(registers_[rd]));
        return 2;
    }

    if ((instruction & 0xe000u) == 0xe000u) {
        i32 offset = static_cast<i32>(instruction & 0x7ffu);
        if (offset & 0x400) offset |= -0x800;
        registers_[15] = pc + 4u + (offset << 1);
        return 3;
    }

    if ((instruction & 0xf000u) == 0xd000u) {
        u32 condition = (instruction >> 8) & 15u;
        if (condition < 14 && conditionPassed(cpsr_, condition)) {
            i32 offset = static_cast<i32>(instruction & 0xffu);
            if (offset & 0x80) offset -= 0x100;
            offset *= 2;
            registers_[15] = pc + 2u + offset;
            return 3;
        }
        return 1;
    }

    if ((instruction & 0xf800u) == 0xb000u) {
        u32 sp = registers_[13];
        u32 rlist = instruction & 0xffu;
        bool pop = (instruction & (1u << 11)) != 0;
        if (pop) {
            for (u32 i = 0; i < 8u; ++i) {
                if (rlist & (1u << i)) {
                    registers_[i] = bus.read32(sp);
                    sp += 4u;
                }
            }
            if (instruction & (1u << 8)) {
                registers_[15] = bus.read32(sp) & ~1u;
                sp += 4u;
            }
            registers_[13] = sp;
        } else {
            for (u32 i = 0; i < 8u; ++i) {
                if (rlist & (1u << i)) {
                    sp -= 4u;
                    bus.write32(sp, registers_[i]);
                }
            }
            registers_[13] = sp;
        }
        return 3;
    }

    if ((instruction & 0xf000u) == 0xe000u) {
        i32 offset = static_cast<i32>(instruction & 0x07ffu) << 21 >> 20;
        registers_[15] = pc + 4u + offset;
        return 3;
    }

    registers_[15] = pc + 2u;
    return 1;
}
