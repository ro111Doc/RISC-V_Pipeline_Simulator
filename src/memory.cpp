#include "memory.h"

#include <stdexcept>
#include <limits>

namespace rv32 {

// ==================================================
// 一、指令存储器 InstructionMemory
// ==================================================


// --------------------------------------------------
// 1. 装载程序
// --------------------------------------------------

void InstructionMemory::load(
    const std::vector<uint32_t>& program)
{
    // 防止程序结束地址超出32位地址范围
    const uint64_t maxInstructions =
        (static_cast<uint64_t>(
            std::numeric_limits<uint32_t>::max()
        ) - INITIAL_PC) / INSTRUCTION_SIZE;

    if (program.size() > maxInstructions) {
        throw std::length_error(
            "Instruction memory overflow"
        );
    }

    instructions = program;
}


// --------------------------------------------------
// 2. 读取指令
// --------------------------------------------------

uint32_t InstructionMemory::read(
    uint32_t address) const
{
    if (!contains(address)) {
        throw std::out_of_range(
            "Invalid instruction address"
        );
    }

    // 将字节地址转换为指令数组下标
    std::size_t index =
        (address - INITIAL_PC) / INSTRUCTION_SIZE;

    return instructions[index];
}


// --------------------------------------------------
// 3. 判断指令地址是否合法
// --------------------------------------------------

bool InstructionMemory::contains(
    uint32_t address) const
{
    // 地址不能小于程序起始地址
    if (address < INITIAL_PC) {
        return false;
    }

    uint32_t offset = address - INITIAL_PC;

    // RV32I指令必须满足4字节对齐
    if (offset % INSTRUCTION_SIZE != 0) {
        return false;
    }

    std::size_t index =
        offset / INSTRUCTION_SIZE;

    return index < instructions.size();
}


// --------------------------------------------------
// 4. 获取程序结束地址
// --------------------------------------------------

uint32_t InstructionMemory::endAddress() const
{
    return static_cast<uint32_t>(
        static_cast<uint64_t>(INITIAL_PC)
        + static_cast<uint64_t>(instructions.size())
        * INSTRUCTION_SIZE
    );
}


// ==================================================
// 二、数据存储器 DataMemory
// ==================================================


// --------------------------------------------------
// 1. 数据存储器复位
// --------------------------------------------------

void DataMemory::reset()
{
    memory.fill(0);
}


// --------------------------------------------------
// 2. 地址合法性检查
// --------------------------------------------------

std::size_t DataMemory::checkAddress(
    uint32_t address,
    std::size_t size) const
{
    // 检查是否为支持的访问长度
    if (size != 1 && size != 2 && size != 4) {
        throw std::invalid_argument(
            "Invalid memory access size"
        );
    }

    // 检查起始地址
    if (address < DATA_MEMORY_BASE) {
        throw std::out_of_range(
            "Data memory address out of range"
        );
    }

    uint64_t offset =
        static_cast<uint64_t>(address)
        - DATA_MEMORY_BASE;

    // 检查整个访问范围，避免越界
    if (offset + size > memory.size()) {
        throw std::out_of_range(
            "Data memory address out of range"
        );
    }

    // 检查地址对齐
    if (address % size != 0) {
        throw std::invalid_argument(
            "Misaligned memory access"
        );
    }

    return static_cast<std::size_t>(offset);
}


// --------------------------------------------------
// 3. 读取一个字节（8 bit）
// --------------------------------------------------

uint8_t DataMemory::readByte(
    uint32_t address) const
{
    std::size_t index =
        checkAddress(address, 1);

    return memory[index];
}


// --------------------------------------------------
// 4. 读取一个半字（16 bit）
// --------------------------------------------------

uint16_t DataMemory::readHalf(
    uint32_t address) const
{
    std::size_t index =
        checkAddress(address, 2);

    // 小端方式拼接两个字节
    return static_cast<uint16_t>(
          static_cast<uint32_t>(memory[index])
        | (static_cast<uint32_t>(
            memory[index + 1]) << 8)
    );
}


// --------------------------------------------------
// 5. 读取一个字（32 bit）
// --------------------------------------------------

uint32_t DataMemory::readWord(
    uint32_t address) const
{
    std::size_t index =
        checkAddress(address, 4);

    // 小端方式拼接四个字节
    return
          static_cast<uint32_t>(memory[index])
        | (static_cast<uint32_t>(
            memory[index + 1]) << 8)
        | (static_cast<uint32_t>(
            memory[index + 2]) << 16)
        | (static_cast<uint32_t>(
            memory[index + 3]) << 24);
}


// --------------------------------------------------
// 6. 写入一个字节（8 bit）
// --------------------------------------------------

void DataMemory::writeByte(
    uint32_t address,
    uint8_t value)
{
    std::size_t index =
        checkAddress(address, 1);

    memory[index] = value;
}


// --------------------------------------------------
// 7. 写入一个半字（16 bit）
// --------------------------------------------------

void DataMemory::writeHalf(
    uint32_t address,
    uint16_t value)
{
    std::size_t index =
        checkAddress(address, 2);

    // 低有效字节存入低地址
    memory[index] =
        static_cast<uint8_t>(value & 0xFFu);

    memory[index + 1] =
        static_cast<uint8_t>(
            (value >> 8) & 0xFFu
        );
}


// --------------------------------------------------
// 8. 写入一个字（32 bit）
// --------------------------------------------------

void DataMemory::writeWord(
    uint32_t address,
    uint32_t value)
{
    std::size_t index =
        checkAddress(address, 4);

    // 将32位数据拆分成四个字节
    memory[index] =
        static_cast<uint8_t>(value & 0xFFu);

    memory[index + 1] =
        static_cast<uint8_t>(
            (value >> 8) & 0xFFu
        );

    memory[index + 2] =
        static_cast<uint8_t>(
            (value >> 16) & 0xFFu
        );

    memory[index + 3] =
        static_cast<uint8_t>(
            (value >> 24) & 0xFFu
        );
}

} // namespace rv32
