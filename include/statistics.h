
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "config.h"
#include "instruction.h"
#include "hazard_unit.h"

namespace rv32 {

// ==================== 流水线阶段 ====================

enum class PipelineStage : uint8_t {
    IF  = 0,
    ID  = 1,
    EX  = 2,
    MEM = 3,
    WB  = 4
};

// ==================== 阶段状态 ====================

enum class StageStatus : uint8_t {
    Empty   = 0,
    Normal  = 1,
    Stalled = 2,
    Bubble  = 3,
    Flushed = 4
};

// ==================== 阶段记录 ====================

struct StageRecord {
    bool valid = false;

    uint64_t instructionId = 0;

    uint32_t pc = 0;
    uint32_t raw = 0;

    PipelineStage stage = PipelineStage::IF;

    StageStatus status = StageStatus::Empty;
};

// ==================== 冒险事件类型 ====================

enum class EventType : uint8_t {
    Forwarding          = 0,
    DataStall           = 1,
    LoadUseStall        = 2,
    PipelineFlush       = 3,
    BranchCorrect       = 4,
    BranchMisprediction = 5,
    JumpRedirect        = 6
};

// ==================== 冒险事件记录 ====================

struct PipelineEvent {
    uint64_t cycle = 0;

    EventType type = EventType::Forwarding;

    uint64_t instructionId = 0;

    uint8_t registerIndex = 255;

    std::string message;
};

// ==================== 单周期记录 ====================

struct CycleRecord {
    uint64_t cycle = 0;

    // 数组顺序：IF、ID、EX、MEM、WB
    std::array<StageRecord, 5> stages{};

    HazardSignals hazards;

    std::vector<PipelineEvent> events;

    bool retired = false;

    InstructionType retiredType =
        InstructionType::INVALID;

    bool branchResolved = false;

    bool branchDirectionCorrect = false;

    bool branchPredictionCorrect = false;

    uint32_t flushedInstructions = 0;

    uint32_t forwardedOperands = 0;
};

// ==================== 性能统计 ====================

struct PerformanceStats {
    uint64_t cycles = 0;

    uint64_t retiredInstructions = 0;

    uint64_t stallCycles = 0;

    uint64_t dataHazards = 0;

    uint64_t loadUseStalls = 0;

    uint64_t forwardingCount = 0;

    uint64_t flushCount = 0;

    uint64_t flushedInstructions = 0;

    uint64_t branchCount = 0;

    uint64_t correctPredictions = 0;

    uint64_t wrongPredictions = 0;

    uint64_t correctDirectionPredictions = 0;

    // 平均每条完成指令所需周期
    double cpi() const;

    // 平均每周期完成的指令数
    double ipc() const;

    // 下一PC预测准确率，返回百分数
    double predictionAccuracy() const;

    // 分支方向预测准确率，返回百分数
    double directionAccuracy() const;
};

// ==================== 多模式性能对比 ====================

struct ComparisonResult {
    RunMode mode = RunMode::Baseline;

    PerformanceStats stats;

    bool finished = false;

    bool resultConsistent = false;

    double speedup = 0.0;
};

// ==================== 统计模块 ====================

class Statistics {
public:

    // 清空全部统计数据和历史记录
    void reset();

    // 记录一个完整时钟周期
    void recordCycle(
        const CycleRecord& record
    );

    // 获取性能统计结果
    const PerformanceStats& getStats() const;

    // 获取全部周期历史
    const std::vector<CycleRecord>&
    getHistory() const;

private:

    PerformanceStats stats;

    std::vector<CycleRecord> history;
};

} // namespace rv32

