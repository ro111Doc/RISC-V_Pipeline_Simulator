#include "alu.h"

#include <stdexcept>

namespace rv32 {

namespace {

// ==================================================
// 内部辅助函数：有符号数比较
// ==================================================

bool signedLessThan(uint32_t a, uint32_t b)
{
    // 翻转符号位，将有符号比较转换为无符号比较
    return (a ^ 0x80000000u)
         < (b ^ 0x80000000u);
}


// ==================================================
// 内部辅助函数：算术右移
// ==================================================

uint32_t arithmeticShiftRight(
    uint32_t value,
    uint32_t amount)
{
    // RV32I只使用移位量的低5位
    amount &= 0x1Fu;

    if (amount == 0) {
        return value;
    }

    // 先执行逻辑右移
    uint32_t result = value >> amount;

    // 如果原数据最高位为1，则高位补1
    if (value & 0x80000000u) {
        result |= 0xFFFFFFFFu << (32u - amount);
    }

    return result;
}

} // anonymous namespace


// ==================================================
// 一、ALU算术逻辑运算
// ==================================================

uint32_t ALU::execute(
    ALUOp op,
    uint32_t operand1,
    uint32_t operand2)
{
    switch (op) {

        // 1. 加法
        case ALUOp::ADD:
            return operand1 + operand2;

        // 2. 减法
        case ALUOp::SUB:
            return operand1 - operand2;

        // 3. 按位与
        case ALUOp::AND:
            return operand1 & operand2;

        // 4. 按位或
        case ALUOp::OR:
            return operand1 | operand2;

        // 5. 按位异或
        case ALUOp::XOR:
            return operand1 ^ operand2;

        // 6. 逻辑左移
        case ALUOp::SLL:
            return operand1 << (operand2 & 0x1Fu);

        // 7. 逻辑右移
        case ALUOp::SRL:
            return operand1 >> (operand2 & 0x1Fu);

        // 8. 算术右移
        case ALUOp::SRA:
            return arithmeticShiftRight(
                operand1,
                operand2
            );

        // 9. 有符号小于比较
        case ALUOp::SLT:
            return signedLessThan(
                operand1,
                operand2
            ) ? 1u : 0u;

        // 10. 无符号小于比较
        case ALUOp::SLTU:
            return operand1 < operand2 ? 1u : 0u;

        // 11. 直接输出操作数2
        // 主要用于LUI指令
        case ALUOp::PASS_B:
            return operand2;

        default:
            throw std::invalid_argument(
                "Invalid ALU operation"
            );
    }
}


// ==================================================
// 二、Branch Decision分支判断
// ==================================================

bool ALU::evaluateBranch(
    BranchType type,
    uint32_t operand1,
    uint32_t operand2)
{
    switch (type) {

        // 非条件分支指令
        case BranchType::None:
            return false;

        // 相等时跳转
        case BranchType::BEQ:
            return operand1 == operand2;

        // 不相等时跳转
        case BranchType::BNE:
            return operand1 != operand2;

        // 有符号小于时跳转
        case BranchType::BLT:
            return signedLessThan(
                operand1,
                operand2
            );

        // 有符号大于等于时跳转
        case BranchType::BGE:
            return !signedLessThan(
                operand1,
                operand2
            );

        // 无符号小于时跳转
        case BranchType::BLTU:
            return operand1 < operand2;

        // 无符号大于等于时跳转
        case BranchType::BGEU:
            return operand1 >= operand2;

        default:
            throw std::invalid_argument(
                "Invalid branch type"
            );
    }
}

} // namespace rv32
