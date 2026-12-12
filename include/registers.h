#ifndef RV32_REGISTERS_H
#define RV32_REGISTERS_H

#include <array>
#include <cstdint>
#include "config.h"

namespace rv32 {

// RISC-V 通用寄存器堆
class RegisterFile {

public:

    // 将所有寄存器复位为0
    void reset();

    // 读取指定寄存器
    uint32_t read(uint8_t index) const;

    // 向指定寄存器写入数据
    void write(uint8_t index, uint32_t value);

    // 获取全部寄存器的当前状态
    const std::array<uint32_t, REGISTER_COUNT>&
    getAll() const;

private:

    // 32个32位通用寄存器
    std::array<uint32_t, REGISTER_COUNT> registers{};

};

} // namespace rv32

#endif
