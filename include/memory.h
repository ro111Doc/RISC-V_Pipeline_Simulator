#ifndef RV32_MEMORY_H
#define RV32_MEMORY_H

#include <array>
#include <vector>
#include <cstdint>
#include <cstddef>

#include "config.h"

namespace rv32 {

// ==================================================
// 1. 指令存储器
// ==================================================

class InstructionMemory {

public:

    // 装载汇编器生成的机器码
    void load(const std::vector<uint32_t>& program);

    // 根据PC读取一条32位指令
    uint32_t read(uint32_t address) const;

    // 判断地址是否对应有效指令
    bool contains(uint32_t address) const;

    // 获取程序结束地址（最后一条指令地址+4）
    uint32_t endAddress() const;

private:

    // 每个元素保存一条32位机器码
    std::vector<uint32_t> instructions;

};


// ==================================================
// 2. 数据存储器
// ==================================================

class DataMemory {

public:

    // 清空数据存储器
    void reset();

    // 读取不同长度的数据
    uint8_t readByte(uint32_t address) const;

    uint16_t readHalf(uint32_t address) const;

    uint32_t readWord(uint32_t address) const;

    // 写入不同长度的数据
    void writeByte(uint32_t address, uint8_t value);

    void writeHalf(uint32_t address, uint16_t value);

    void writeWord(uint32_t address, uint32_t value);

private:

    // 64KB字节寻址存储空间
    std::array<uint8_t, DATA_MEMORY_SIZE> memory{};

    // 检查地址范围和对齐情况，返回数组下标
    std::size_t checkAddress(
        uint32_t address,
        std::size_t size
    ) const;

};

} // namespace rv32

#endif
