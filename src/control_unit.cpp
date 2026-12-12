#include "control_unit.h"

#include <stdexcept>

namespace rv32 {

namespace {

// ==================================================
// 一、内部辅助函数
// ==================================================

// R型算术逻辑指令
void configureRType(
    ControlSignals& control,
    ALUOp op)
{
    control.RegWrite = true;
    control.AluSrc1 = ALUSrc1::Register;
    control.AluSrc2 = ALUSrc2::Register;
    control.AluContrl = op;
}


// I型算术逻辑指令
void configureIType(
    ControlSignals& control,
    ALUOp op)
{
    control.RegWrite = true;
    control.AluSrc1 = ALUSrc1::Register;
    control.AluSrc2 = ALUSrc2::Immediate;
    control.AluContrl = op;
}


// Load加载指令
void configureLoad(
    ControlSignals& control,
    MemoryAccess size,
    bool isUnsigned)
{
    control.RegWrite = true;

    control.AluSrc1 = ALUSrc1::Register;
    control.AluSrc2 = ALUSrc2::Immediate;
    control.AluContrl = ALUOp::ADD;

    control.MemRead = true;
    control.MemSize = size;
    control.LoadUnsigned = isUnsigned;

    control.MemToReg = true;
}


// Store存储指令
void configureStore(
    ControlSignals& control,
    MemoryAccess size,
    uint8_t writeMask)
{
    control.RegWrite = false;

    control.AluSrc1 = ALUSrc1::Register;
    control.AluSrc2 = ALUSrc2::Immediate;
    control.AluContrl = ALUOp::ADD;

    control.MemSize = size;
    control.MemWrite = writeMask;
}


// B型条件分支指令
void configureBranch(
    ControlSignals& control,
    BranchType type)
{
    control.RegWrite = false;

    // ALU用于计算分支目标地址PC+imm
    control.AluSrc1 = ALUSrc1::PC;
    control.AluSrc2 = ALUSrc2::Immediate;
    control.AluContrl = ALUOp::ADD;

    // 分支条件由Branch Decision独立判断
    control.Branch = type;
}

} // anonymous namespace


// ==================================================
// 二、控制信号生成函数
// ==================================================

ControlSignals generateControlSignals(
    const Instruction& instruction)
{
    // 所有控制信号使用头文件中的默认值
    ControlSignals control{};

    if (instruction.type == InstructionType::INVALID) {
        throw std::invalid_argument(
            "Cannot generate control signals "
            "for an invalid instruction"
        );
    }

    // RegRead:
    // bit0表示读取rs1
    // bit1表示读取rs2
    control.RegRead =
        static_cast<uint8_t>(
            (instruction.usesRs1 ? 0x1u : 0u) |
            (instruction.usesRs2 ? 0x2u : 0u)
        );

    control.ImmType = instruction.format;


    switch (instruction.type) {

        // ==========================================
        // 1. R型算术逻辑指令（10条）
        // ==========================================

        case InstructionType::ADD:
            configureRType(control, ALUOp::ADD);
            break;

        case InstructionType::SUB:
            configureRType(control, ALUOp::SUB);
            break;

        case InstructionType::SLL:
            configureRType(control, ALUOp::SLL);
            break;

        case InstructionType::SLT:
            configureRType(control, ALUOp::SLT);
            break;

        case InstructionType::SLTU:
            configureRType(control, ALUOp::SLTU);
            break;

        case InstructionType::XOR:
            configureRType(control, ALUOp::XOR);
            break;

        case InstructionType::SRL:
            configureRType(control, ALUOp::SRL);
            break;

        case InstructionType::SRA:
            configureRType(control, ALUOp::SRA);
            break;

        case InstructionType::OR:
            configureRType(control, ALUOp::OR);
            break;

        case InstructionType::AND:
            configureRType(control, ALUOp::AND);
            break;


        // ==========================================
        // 2. I型算术逻辑指令（9条）
        // ==========================================

        case InstructionType::ADDI:
            configureIType(control, ALUOp::ADD);
            break;

        case InstructionType::SLTI:
            configureIType(control, ALUOp::SLT);
            break;

        case InstructionType::SLTIU:
            configureIType(control, ALUOp::SLTU);
            break;

        case InstructionType::XORI:
            configureIType(control, ALUOp::XOR);
            break;

        case InstructionType::ORI:
            configureIType(control, ALUOp::OR);
            break;

        case InstructionType::ANDI:
            configureIType(control, ALUOp::AND);
            break;

        case InstructionType::SLLI:
            configureIType(control, ALUOp::SLL);
            break;

        case InstructionType::SRLI:
            configureIType(control, ALUOp::SRL);
            break;

        case InstructionType::SRAI:
            configureIType(control, ALUOp::SRA);
            break;


        // ==========================================
        // 3. Load加载指令（5条）
        // ==========================================

        case InstructionType::LB:
            configureLoad(
                control, MemoryAccess::Byte, false);
            break;

        case InstructionType::LH:
            configureLoad(
                control, MemoryAccess::Half, false);
            break;

        case InstructionType::LW:
            configureLoad(
                control, MemoryAccess::Word, false);
            break;

        case InstructionType::LBU:
            configureLoad(
                control, MemoryAccess::Byte, true);
            break;

        case InstructionType::LHU:
            configureLoad(
                control, MemoryAccess::Half, true);
            break;


        // ==========================================
        // 4. S型存储指令（3条）
        // ==========================================

        case InstructionType::SB:
            configureStore(
                control, MemoryAccess::Byte, 0x1u);
            break;

        case InstructionType::SH:
            configureStore(
                control, MemoryAccess::Half, 0x3u);
            break;

        case InstructionType::SW:
            configureStore(
                control, MemoryAccess::Word, 0xFu);
            break;


        // ==========================================
        // 5. B型条件分支指令（6条）
        // ==========================================

        case InstructionType::BEQ:
            configureBranch(control, BranchType::BEQ);
            break;

        case InstructionType::BNE:
            configureBranch(control, BranchType::BNE);
            break;

        case InstructionType::BLT:
            configureBranch(control, BranchType::BLT);
            break;

        case InstructionType::BGE:
            configureBranch(control, BranchType::BGE);
            break;

        case InstructionType::BLTU:
            configureBranch(control, BranchType::BLTU);
            break;

        case InstructionType::BGEU:
            configureBranch(control, BranchType::BGEU);
            break;


        // ==========================================
        // 6. U型指令（2条）
        // ==========================================

        case InstructionType::LUI:
            control.RegWrite = true;
            control.AluSrc2 = ALUSrc2::Immediate;
            control.AluContrl = ALUOp::PASS_B;
            break;

        case InstructionType::AUIPC:
            control.RegWrite = true;
            control.AluSrc1 = ALUSrc1::PC;
            control.AluSrc2 = ALUSrc2::Immediate;
            control.AluContrl = ALUOp::ADD;
            break;


        // ==========================================
        // 7. JAL直接跳转指令
        // ==========================================

        case InstructionType::JAL:
            control.RegWrite = true;
            control.Jal = true;
            control.LoadNpc = true;

            control.AluSrc1 = ALUSrc1::PC;
            control.AluSrc2 = ALUSrc2::Immediate;
            control.AluContrl = ALUOp::ADD;
            break;


        // ==========================================
        // 8. JALR间接跳转指令
        // ==========================================

        case InstructionType::JALR:
            control.RegWrite = true;
            control.Jalr = true;
            control.LoadNpc = true;

            control.AluSrc1 = ALUSrc1::Register;
            control.AluSrc2 = ALUSrc2::Immediate;
            control.AluContrl = ALUOp::ADD;
            break;


        // ==========================================
        // 9. 非法或暂不支持的指令
        // ==========================================

        default:
            throw std::invalid_argument(
                "Unsupported instruction type"
            );
    }

    return control;
}

} // namespace rv32
