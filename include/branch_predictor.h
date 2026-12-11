
#pragma once

#include <array>
#include <cstdint>

#include "config.h"

namespace rv32 {

// ==================== BHT表项 ====================

struct BHTEntry {
    bool valid = false;

    uint32_t tag = 0;

    uint8_t counter = 0;
};

// ==================== BTB表项 ====================

struct BTBEntry {
    bool valid = false;

    uint32_t tag = 0;

    uint32_t target = 0;
};

// ==================== 预测结果 ====================

struct PredictionResult {
    bool predictionMade = false;

    bool taken = false;

    bool btbHit = false;

    uint32_t nextPC = 0;

    uint8_t counter = 0;
};

// ==================== 分支预测器 ====================

class BranchPredictor {
public:

    // 清空BHT和BTB，保留当前预测模式
    void reset();

    // 设置预测模式
    void setMode(PredictorMode mode);

    // 根据PC和机器指令生成预测结果
    PredictionResult predict(
        uint32_t pc,
        uint32_t raw
    ) const;

    // 根据实际分支结果更新预测器
    void update(
        uint32_t pc,
        bool actualTaken,
        uint32_t actualTarget
    );

    // 获取BHT只读数据
    const std::array<BHTEntry, BHT_SIZE>&
    getBHT() const;

    // 获取BTB只读数据
    const std::array<BTBEntry, BTB_SIZE>&
    getBTB() const;

private:

    PredictorMode mode =
        PredictorMode::StaticNotTaken;

    std::array<BHTEntry, BHT_SIZE> bht{};

    std::array<BTBEntry, BTB_SIZE> btb{};
};

} // namespace rv32

