#pragma once

#include <cstdint>
#include "instruction.h"

namespace rv32 {

// ==================================================
// 1. ALU 运算类型
// ==================================================

enum class ALUOp : uint8_t {
    ADD    = 0,
    SUB    = 1,
    AND    = 2,
    OR     = 3,
    XOR    = 4,
    SLL    = 5,
    SRL    = 6,
    SRA    = 7,
    SLT    = 8,
    SLTU   = 9,
    PASS_B = 10
};


// ==================================================
// 2. ALU 第一个操作数来源
// ==================================================

enum class ALUSrc1 : uint8_t {
    Register = 0,
    PC       = 1
};


// ==================================================
// 3. ALU 第二个操作数来源
// ==================================================

enum class ALUSrc2 : uint8_t {
    Register  = 0,
    Immediate = 1
};


// ==================================================
// 4. 条件分支类型
// ==================================================

enum class BranchType : uint8_t {
    None = 0,
    BEQ  = 1,
    BNE  = 2,
    BLT  = 3,
    BGE  = 4,
    BLTU = 5,
    BGEU = 6
};


// ==================================================
// 5. 内存访问长度
// ==================================================

enum class MemoryAccess : uint8_t {
    None = 0,
    Byte = 1,
    Half = 2,
    Word = 4
};


// ==================================================
// 6. 控制信号结构体
// ==================================================

struct ControlSignals {

    // 寄存器控制
    // bit0：读取 rs1
    // bit1：读取 rs2
    uint8_t RegRead = 0;
    bool RegWrite = false;

    // ALU 控制
    ALUSrc1 AluSrc1 = ALUSrc1::Register;
    ALUSrc2 AluSrc2 = ALUSrc2::Register;
    ALUOp AluContrl = ALUOp::ADD;

    // 立即数类型
    InstructionFormat ImmType =
        InstructionFormat::Invalid;

    // 内存控制
    bool MemRead = false;

    // 基础写入掩码：
    // 0000：不写入
    // 0001：字节写入
    // 0011：半字写入
    // 1111：字写入
    uint8_t MemWrite = 0;

    MemoryAccess MemSize = MemoryAccess::None;

    // 加载时是否采用零扩展
    bool LoadUnsigned = false;

    // 写回数据选择
    bool MemToReg = false;
    bool LoadNpc = false;

    // 跳转控制
    bool Jal = false;
    bool Jalr = false;

    // 条件分支控制
    BranchType Branch = BranchType::None;
};


// ==================================================
// 7. 控制单元接口
// ==================================================

// 根据译码后的指令生成控制信号
ControlSignals generateControlSignals(
    const Instruction& instruction
);

} // namespace rv32
