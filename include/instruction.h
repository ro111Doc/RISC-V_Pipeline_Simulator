#pragma once

#include <cstdint>
#include <string>

namespace rv32 {

// ==================================================
// 1. RISC-V 指令格式
// ==================================================

enum class InstructionFormat : uint8_t {
    R       = 0,
    I       = 1,
    S       = 2,
    B       = 3,
    U       = 4,
    J       = 5,
    Invalid = 255
};


// ==================================================
// 2. RISC-V 指令类型
// 共支持 37 条常用 RV32I 指令
// ==================================================

enum class InstructionType : uint8_t {

    INVALID = 0,

    // R 型：寄存器算术与逻辑运算
    ADD,
    SUB,
    SLL,
    SLT,
    SLTU,
    XOR,
    SRL,
    SRA,
    OR,
    AND,

    // I 型：立即数算术与逻辑运算
    ADDI,
    SLTI,
    SLTIU,
    XORI,
    ORI,
    ANDI,
    SLLI,
    SRLI,
    SRAI,

    // I 型：加载指令
    LB,
    LH,
    LW,
    LBU,
    LHU,

    // S 型：存储指令
    SB,
    SH,
    SW,

    // B 型：条件分支指令
    BEQ,
    BNE,
    BLT,
    BGE,
    BLTU,
    BGEU,

    // U 型：高位立即数指令
    LUI,
    AUIPC,

    // 无条件跳转指令
    JAL,
    JALR
};


// ==================================================
// 3. Opcode 编码
// ==================================================

inline constexpr uint8_t OPCODE_R_TYPE = 0x33;
inline constexpr uint8_t OPCODE_I_TYPE = 0x13;
inline constexpr uint8_t OPCODE_LOAD   = 0x03;
inline constexpr uint8_t OPCODE_STORE  = 0x23;
inline constexpr uint8_t OPCODE_BRANCH = 0x63;
inline constexpr uint8_t OPCODE_LUI    = 0x37;
inline constexpr uint8_t OPCODE_AUIPC  = 0x17;
inline constexpr uint8_t OPCODE_JAL    = 0x6F;
inline constexpr uint8_t OPCODE_JALR   = 0x67;


// ==================================================
// 4. 指令信息结构体
// ==================================================

struct Instruction {

    // 原始 32 位机器码
    uint32_t raw = 0;

    // 指令类型与指令格式
    InstructionType type =
        InstructionType::INVALID;

    InstructionFormat format =
        InstructionFormat::Invalid;

    // 操作码及功能字段
    uint8_t opcode = 0;
    uint8_t funct3 = 0;
    uint8_t funct7 = 0;

    // 源寄存器和目的寄存器
    uint8_t rs1 = 0;
    uint8_t rs2 = 0;
    uint8_t rd = 0;

    // 经过符号扩展或相应处理的立即数
    int32_t imm = 0;

    // 是否实际使用对应源寄存器
    bool usesRs1 = false;
    bool usesRs2 = false;
};


// ==================================================
// 5. 指令译码接口
// ==================================================

// 将 32 位机器码转换为指令结构体
Instruction decodeInstruction(uint32_t raw);


// ==================================================
// 6. 指令反汇编接口
// ==================================================

// 将指令结构体转换为可读的汇编字符串
std::string disassembleInstruction(
    const Instruction& instruction
);

} // namespace rv32
