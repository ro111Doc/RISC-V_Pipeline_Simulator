#pragma once

#include <cstdint>
#include <cstddef>

namespace rv32 {

// ==================================================
// 1. RISC-V 基础配置
// ==================================================

// RV32I 寄存器及数据位宽
inline constexpr uint32_t XLEN = 32;

// 通用寄存器数量
inline constexpr std::size_t REGISTER_COUNT = 32;

// 每条机器指令占用的字节数
inline constexpr uint32_t INSTRUCTION_SIZE = 4;

// 初始程序计数器
inline constexpr uint32_t INITIAL_PC = 0x00000000;

// 零寄存器编号
inline constexpr uint8_t ZERO_REGISTER = 0;


// ==================================================
// 2. 数据存储器配置
// ==================================================

// 数据存储器起始地址
inline constexpr uint32_t DATA_MEMORY_BASE = 0x00000000;

// 数据存储器容量：64 KB
inline constexpr std::size_t DATA_MEMORY_SIZE = 64 * 1024;


// ==================================================
// 3. 分支预测器配置
// ==================================================

// 分支历史表大小
inline constexpr std::size_t BHT_SIZE = 64;

// 分支目标缓冲器大小
inline constexpr std::size_t BTB_SIZE = 64;

// 二位饱和计数器初始状态：弱不跳转
inline constexpr uint8_t PREDICTOR_INITIAL_STATE = 1;


// ==================================================
// 4. 模拟器运行配置
// ==================================================

// 最大执行周期数，防止程序无限运行
inline constexpr uint64_t MAX_CYCLES = 100000;

// GUI 自动运行时的默认周期间隔（毫秒）
inline constexpr int GUI_INTERVAL_MS = 300;


// ==================================================
// 5. 分支预测模式
// ==================================================

enum class PredictorMode : uint8_t {
    StaticNotTaken = 0,  // 静态不跳转
    OneBit         = 1,  // 一位动态预测
    TwoBit         = 2   // 二位动态预测
};


// ==================================================
// 6. 模拟器运行模式
// ==================================================

enum class RunMode : uint8_t {
    Baseline      = 0,   // 无前递 + 静态预测
    Forwarding    = 1,   // 有前递 + 静态预测
    OneBitPredict = 2,   // 有前递 + 一位预测
    TwoBitPredict = 3    // 有前递 + 二位预测
};


// ==================================================
// 7. CPU 配置结构体
// ==================================================

struct CPUConfig {
    bool enableForwarding = true;

    PredictorMode predictorMode =
        PredictorMode::StaticNotTaken;

    uint64_t maxCycles = MAX_CYCLES;
};


// ==================================================
// 8. 根据运行模式生成 CPU 配置
// ==================================================

inline CPUConfig makeConfig(RunMode mode)
{
    CPUConfig config;

    switch (mode) {

        case RunMode::Baseline:
            config.enableForwarding = false;
            config.predictorMode =
                PredictorMode::StaticNotTaken;
            break;

        case RunMode::Forwarding:
            config.enableForwarding = true;
            config.predictorMode =
                PredictorMode::StaticNotTaken;
            break;

        case RunMode::OneBitPredict:
            config.enableForwarding = true;
            config.predictorMode =
                PredictorMode::OneBit;
            break;

        case RunMode::TwoBitPredict:
            config.enableForwarding = true;
            config.predictorMode =
                PredictorMode::TwoBit;
            break;
    }

    return config;
}

} // namespace rv32
