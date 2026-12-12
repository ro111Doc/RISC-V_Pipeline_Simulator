#pragma once

#include <array>
#include <vector>
#include <string>
#include <cstdint>

#include "config.h"
#include "pipeline.h"
#include "registers.h"
#include "memory.h"
#include "hazard_unit.h"
#include "branch_predictor.h"
#include "statistics.h"

namespace rv32 {

// ==================================================
// 1. CPU运行状态快照
// ==================================================

struct CPUSnapshot {

    uint64_t cycle = 0;

    uint32_t pc = INITIAL_PC;

    PipelineState pipeline;

    std::array<uint32_t, REGISTER_COUNT> registers{};

    CycleRecord lastCycle;

    PerformanceStats stats;

    CPUConfig config;

    std::array<BHTEntry, BHT_SIZE> bht{};

    std::array<BTBEntry, BTB_SIZE> btb{};

    bool finished = false;

    bool faulted = false;

    std::string errorMessage;
};


// ==================================================
// 2. CPU统一管理模块
// ==================================================

class CPU {

public:

    CPU();

    // 程序管理
    void loadProgram(
        const std::vector<uint32_t>& machineCode
    );

    void reset();

    // 运行控制
    bool step();

    void run();

    bool isFinished() const;

    bool isFaulted() const;

    // 运行模式配置
    void setConfig(const CPUConfig& config);

    CPUConfig getConfig() const;

    // PC与寄存器访问
    uint32_t getPC() const;

    uint32_t getRegister(uint8_t index) const;

    void setRegister(
        uint8_t index,
        uint32_t value
    );

    // 数据存储器访问
    uint32_t readMemoryWord(
        uint32_t address
    ) const;

    uint8_t readMemoryByte(
        uint32_t address
    ) const;

    void writeMemoryWord(
        uint32_t address,
        uint32_t value
    );

    // 获取CPU完整状态
    CPUSnapshot getSnapshot() const;

    // 获取性能统计数据
    const PerformanceStats& getStats() const;

    // 获取历史流水线周期记录
    const std::vector<CycleRecord>&
    getHistory() const;


private:

    // CPU核心功能模块
    RegisterFile registers;

    InstructionMemory instructionMemory;

    DataMemory dataMemory;

    Pipeline pipeline;

    HazardUnit hazardUnit;

    BranchPredictor predictor;

    Statistics statistics;

    // CPU运行配置
    CPUConfig config;

    // 当前周期记录
    CycleRecord lastCycle;

    // 程序运行状态
    bool finished = false;

    bool faulted = false;

    std::string errorMessage;

    // 检查程序是否正常执行结束
    bool programCompleted() const;

    // 设置CPU异常状态
    void setFault(const std::string& message);

};

} // namespace rv32
