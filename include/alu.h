#ifndef RV32_ALU_H
#define RV32_ALU_H

#include <cstdint>
#include "control_unit.h"

namespace rv32 {

// 算术逻辑单元及分支判断模块
class ALU {

public:

    // 根据ALU控制信号执行运算
    static uint32_t execute(
        ALUOp op,
        uint32_t operand1,
        uint32_t operand2
    );

    // 根据分支类型判断跳转条件
    static bool evaluateBranch(
        BranchType type,
        uint32_t operand1,
        uint32_t operand2
    );

};

} // namespace rv32

#endif
