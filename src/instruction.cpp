#include "instruction.h"

#include <sstream>

namespace rv32 {

namespace {

// ==================================================
// 1. 辅助函数：立即数符号扩展
// ==================================================

int32_t signExtend(uint32_t value, unsigned bits)
{
    const uint32_t signBit = 1u << (bits - 1);
    const uint32_t mask = (1u << bits) - 1u;

    value &= mask;

    if (value & signBit) {
        return static_cast<int32_t>(
            static_cast<int64_t>(value) -
            (int64_t{1} << bits)
        );
    }

    return static_cast<int32_t>(value);
}


// ==================================================
// 2. 辅助函数：获取寄存器名称
// ==================================================

std::string registerName(uint8_t index)
{
    return "x" + std::to_string(index);
}


// ==================================================
// 3. 辅助函数：获取指令助记符
// ==================================================

const char* getMnemonic(InstructionType type)
{
    using T = InstructionType;

    switch (type) {

        case T::ADD:   return "add";
        case T::SUB:   return "sub";
        case T::SLL:   return "sll";
        case T::SLT:   return "slt";
        case T::SLTU:  return "sltu";
        case T::XOR:   return "xor";
        case T::SRL:   return "srl";
        case T::SRA:   return "sra";
        case T::OR:    return "or";
        case T::AND:   return "and";

        case T::ADDI:  return "addi";
        case T::SLTI:  return "slti";
        case T::SLTIU: return "sltiu";
        case T::XORI:  return "xori";
        case T::ORI:   return "ori";
        case T::ANDI:  return "andi";
        case T::SLLI:  return "slli";
        case T::SRLI:  return "srli";
        case T::SRAI:  return "srai";

        case T::LB:    return "lb";
        case T::LH:    return "lh";
        case T::LW:    return "lw";
        case T::LBU:   return "lbu";
        case T::LHU:   return "lhu";

        case T::SB:    return "sb";
        case T::SH:    return "sh";
        case T::SW:    return "sw";

        case T::BEQ:   return "beq";
        case T::BNE:   return "bne";
        case T::BLT:   return "blt";
        case T::BGE:   return "bge";
        case T::BLTU:  return "bltu";
        case T::BGEU:  return "bgeu";

        case T::LUI:   return "lui";
        case T::AUIPC: return "auipc";

        case T::JAL:   return "jal";
        case T::JALR:  return "jalr";

        default:       return "invalid";
    }
}

} // anonymous namespace


// ==================================================
// 4. 指令译码函数
// ==================================================

Instruction decodeInstruction(uint32_t raw)
{
    using T = InstructionType;
    using F = InstructionFormat;

    Instruction inst;

    inst.raw = raw;

    // 提取机器码中的固定字段
    inst.opcode = raw & 0x7F;
    inst.rd     = (raw >> 7)  & 0x1F;
    inst.funct3 = (raw >> 12) & 0x07;
    inst.rs1    = (raw >> 15) & 0x1F;
    inst.rs2    = (raw >> 20) & 0x1F;
    inst.funct7 = (raw >> 25) & 0x7F;

    switch (inst.opcode) {

        // ==========================================
        // R 型指令
        // ==========================================

        case OPCODE_R_TYPE: {

            inst.format = F::R;
            inst.usesRs1 = true;
            inst.usesRs2 = true;

            // 本项目不支持 M 扩展等其他编码
            if (inst.funct7 == 0x00) {

                switch (inst.funct3) {
                    case 0x0: inst.type = T::ADD;  break;
                    case 0x1: inst.type = T::SLL;  break;
                    case 0x2: inst.type = T::SLT;  break;
                    case 0x3: inst.type = T::SLTU; break;
                    case 0x4: inst.type = T::XOR;  break;
                    case 0x5: inst.type = T::SRL;  break;
                    case 0x6: inst.type = T::OR;   break;
                    case 0x7: inst.type = T::AND;  break;
                }

            } else if (inst.funct7 == 0x20) {

                if (inst.funct3 == 0x0) {
                    inst.type = T::SUB;
                } else if (inst.funct3 == 0x5) {
                    inst.type = T::SRA;
                }
            }

            break;
        }


        // ==========================================
        // I 型：立即数算术及逻辑运算
        // ==========================================

        case OPCODE_I_TYPE: {

            inst.format = F::I;
            inst.usesRs1 = true;

            inst.imm = signExtend(raw >> 20, 12);

            switch (inst.funct3) {

                case 0x0:
                    inst.type = T::ADDI;
                    break;

                case 0x2:
                    inst.type = T::SLTI;
                    break;

                case 0x3:
                    inst.type = T::SLTIU;
                    break;

                case 0x4:
                    inst.type = T::XORI;
                    break;

                case 0x6:
                    inst.type = T::ORI;
                    break;

                case 0x7:
                    inst.type = T::ANDI;
                    break;

                case 0x1:
                    if (inst.funct7 == 0x00) {
                        inst.type = T::SLLI;
                        inst.imm = (raw >> 20) & 0x1F;
                    }
                    break;

                case 0x5:
                    if (inst.funct7 == 0x00) {
                        inst.type = T::SRLI;
                    } else if (inst.funct7 == 0x20) {
                        inst.type = T::SRAI;
                    }

                    inst.imm = (raw >> 20) & 0x1F;
                    break;
            }

            break;
        }


        // ==========================================
        // I 型：Load 加载指令
        // ==========================================

        case OPCODE_LOAD: {

            inst.format = F::I;
            inst.usesRs1 = true;

            inst.imm = signExtend(raw >> 20, 12);

            switch (inst.funct3) {
                case 0x0: inst.type = T::LB;  break;
                case 0x1: inst.type = T::LH;  break;
                case 0x2: inst.type = T::LW;  break;
                case 0x4: inst.type = T::LBU; break;
                case 0x5: inst.type = T::LHU; break;
            }

            break;
        }


        // ==========================================
        // S 型：Store 存储指令
        // ==========================================

        case OPCODE_STORE: {

            inst.format = F::S;
            inst.usesRs1 = true;
            inst.usesRs2 = true;

            uint32_t imm =
                ((raw >> 25) << 5) |
                ((raw >> 7) & 0x1F);

            inst.imm = signExtend(imm, 12);

            switch (inst.funct3) {
                case 0x0: inst.type = T::SB; break;
                case 0x1: inst.type = T::SH; break;
                case 0x2: inst.type = T::SW; break;
            }

            break;
        }


        // ==========================================
        // B 型：条件分支指令
        // ==========================================

        case OPCODE_BRANCH: {

            inst.format = F::B;
            inst.usesRs1 = true;
            inst.usesRs2 = true;

            uint32_t imm =
                (((raw >> 31) & 0x01) << 12) |
                (((raw >> 7)  & 0x01) << 11) |
                (((raw >> 25) & 0x3F) << 5)  |
                (((raw >> 8)  & 0x0F) << 1);

            inst.imm = signExtend(imm, 13);

            switch (inst.funct3) {
                case 0x0: inst.type = T::BEQ;  break;
                case 0x1: inst.type = T::BNE;  break;
                case 0x4: inst.type = T::BLT;  break;
                case 0x5: inst.type = T::BGE;  break;
                case 0x6: inst.type = T::BLTU; break;
                case 0x7: inst.type = T::BGEU; break;
            }

            break;
        }


        // ==========================================
        // U 型：LUI、AUIPC
        // ==========================================

        case OPCODE_LUI:
        case OPCODE_AUIPC: {

            inst.format = F::U;

            // U 型立即数放在高 20 位
            inst.imm = static_cast<int32_t>(
                static_cast<int64_t>(
                    signExtend(raw >> 12, 20)
                ) * 4096
            );

            inst.type =
                inst.opcode == OPCODE_LUI
                ? T::LUI
                : T::AUIPC;

            break;
        }


        // ==========================================
        // J 型：JAL
        // ==========================================

        case OPCODE_JAL: {

            inst.format = F::J;
            inst.type = T::JAL;

            uint32_t imm =
                (((raw >> 31) & 0x001) << 20) |
                (((raw >> 12) & 0x0FF) << 12) |
                (((raw >> 20) & 0x001) << 11) |
                (((raw >> 21) & 0x3FF) << 1);

            inst.imm = signExtend(imm, 21);

            break;
        }


        // ==========================================
        // I 型：JALR
        // ==========================================

        case OPCODE_JALR: {

            inst.format = F::I;
            inst.usesRs1 = true;

            inst.imm = signExtend(raw >> 20, 12);

            if (inst.funct3 == 0x0) {
                inst.type = T::JALR;
            }

            break;
        }


        // ==========================================
        // 未知或不支持的指令
        // ==========================================

        default:
            break;
    }


    // ==============================================
    // 清理非法指令的信息
    // ==============================================

    if (inst.type == T::INVALID) {

        inst.format = F::Invalid;
        inst.usesRs1 = false;
        inst.usesRs2 = false;
        inst.imm = 0;
    }

    // 不使用的寄存器字段统一清零
    if (!inst.usesRs1) {
        inst.rs1 = 0;
    }

    if (!inst.usesRs2) {
        inst.rs2 = 0;
    }

    // S 型、B 型及非法指令没有目的寄存器
    if (inst.format == F::S ||
        inst.format == F::B ||
        inst.format == F::Invalid) {

        inst.rd = 0;
    }

    return inst;
}


// ==================================================
// 5. 指令反汇编函数
// ==================================================

std::string disassembleInstruction(
    const Instruction& inst)
{
    using T = InstructionType;
    using F = InstructionFormat;

    if (inst.type == T::INVALID) {
        return "invalid";
    }

    std::ostringstream out;

    out << getMnemonic(inst.type) << " ";

    switch (inst.format) {

        // R 型：add rd, rs1, rs2
        case F::R:

            out << registerName(inst.rd) << ", "
                << registerName(inst.rs1) << ", "
                << registerName(inst.rs2);

            break;


        // I 型
        case F::I:

            if (inst.opcode == OPCODE_LOAD ||
                inst.type == T::JALR) {

                // lw rd, imm(rs1)
                out << registerName(inst.rd) << ", "
                    << inst.imm << "("
                    << registerName(inst.rs1) << ")";

            } else {

                // addi rd, rs1, imm
                out << registerName(inst.rd) << ", "
                    << registerName(inst.rs1) << ", "
                    << inst.imm;
            }

            break;


        // S 型：sw rs2, imm(rs1)
        case F::S:

            out << registerName(inst.rs2) << ", "
                << inst.imm << "("
                << registerName(inst.rs1) << ")";

            break;


        // B 型：beq rs1, rs2, offset
        case F::B:

            out << registerName(inst.rs1) << ", "
                << registerName(inst.rs2) << ", "
                << inst.imm;

            break;


        // U 型：lui rd, imm20
        case F::U:

            out << registerName(inst.rd) << ", 0x"
                << std::hex
                << (static_cast<uint32_t>(inst.imm) >> 12);

            break;


        // J 型：jal rd, offset
        case F::J:

            out << registerName(inst.rd) << ", "
                << inst.imm;

            break;


        default:
            return "invalid";
    }

    return out.str();
}

} // namespace rv32
