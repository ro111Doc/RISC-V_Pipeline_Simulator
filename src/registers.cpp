#include "registers.h"

#include <stdexcept>

namespace rv32 {

// ==================================================
// 1. 寄存器复位
// ==================================================

void RegisterFile::reset()
{
    // 将所有寄存器初始化为0
    registers.fill(0);
}


// ==================================================
// 2. 读取寄存器
// ==================================================

uint32_t RegisterFile::read(uint8_t index) const
{
    // 检查寄存器编号是否合法
    if (index >= REGISTER_COUNT) {
        throw std::out_of_range(
            "Invalid register index"
        );
    }

    // x0始终返回0
    if (index == ZERO_REGISTER) {
        return 0;
    }

    return registers[index];
}


// ==================================================
// 3. 写入寄存器
// ==================================================

void RegisterFile::write(
    uint8_t index,
    uint32_t value)
{
    // 检查寄存器编号是否合法
    if (index >= REGISTER_COUNT) {
        throw std::out_of_range(
            "Invalid register index"
        );
    }

    // 禁止修改x0寄存器
    if (index == ZERO_REGISTER) {
        return;
    }

    registers[index] = value;
}


// ==================================================
// 4. 获取全部寄存器状态
// ==================================================

const std::array<uint32_t, REGISTER_COUNT>&
RegisterFile::getAll() const
{
    return registers;
}

} // namespace rv32
