
#include "statistics.h"

namespace rv32 {

// ============================================================
// 1. 重置统计信息
// ============================================================

void Statistics::reset()
{
    stats = PerformanceStats{};
    history.clear();
}


// ============================================================
// 2. 记录一个时钟周期
//
// 约定：
// - 每调用一次 recordCycle，表示记录一个完整周期。
// - stallCycles 按发生停顿的周期数统计，不按停顿信号数量统计。
// - forwardingCount 使用 CycleRecord 中的 forwardedOperands。
// - branchPredictionCorrect 表示下一 PC 预测是否正确。
// - branchDirectionCorrect 单独表示分支方向预测是否正确。
// ============================================================

void Statistics::recordCycle(const CycleRecord& record)
{
    // 保存周期历史
    history.push_back(record);

    // 周期数：每条 CycleRecord 对应一个周期
    ++stats.cycles;

    // ------------------------------
    // 停顿统计
    // ------------------------------

    if (record.hazards.StallF || record.hazards.StallD) {
        ++stats.stallCycles;
    }

    if (record.hazards.dataHazard) {
        ++stats.dataHazards;
    }

    if (record.hazards.loadUseHazard) {
        ++stats.loadUseStalls;
    }

    // ------------------------------
    // 前递统计
    // ------------------------------

    stats.forwardingCount += record.forwardedOperands;

    // ------------------------------
    // 冲刷统计
    // ------------------------------

    stats.flushedInstructions += record.flushedInstructions;

    for (const PipelineEvent& event : record.events) {
        if (event.type == EventType::PipelineFlush) {
            ++stats.flushCount;
        }
    }

    // ------------------------------
    // 指令退役统计
    // ------------------------------

    if (record.retired) {
        ++stats.retiredInstructions;
    }

    // ------------------------------
    // 分支预测统计
    // ------------------------------

    if (record.branchResolved) {
        ++stats.branchCount;

        // 下一 PC 是否预测正确
        if (record.branchPredictionCorrect) {
            ++stats.correctPredictions;
        }
        else {
            ++stats.wrongPredictions;
        }

        // 方向预测是否正确
        if (record.branchDirectionCorrect) {
            ++stats.correctDirectionPredictions;
        }
    }
}


// ============================================================
// 3. 获取性能统计结果
// ============================================================

const PerformanceStats& Statistics::getStats() const
{
    return stats;
}


// ============================================================
// 4. 获取完整流水线历史
// ============================================================

const std::vector<CycleRecord>& Statistics::getHistory() const
{
    return history;
}


// ============================================================
// 5. CPI：平均每条退役指令所需周期数
// CPI = 总周期数 / 退役指令数
// ============================================================

double PerformanceStats::cpi() const
{
    if (retiredInstructions == 0) {
        return 0.0;
    }

    return static_cast<double>(cycles) /
           static_cast<double>(retiredInstructions);
}


// ============================================================
// 6. IPC：平均每周期退役指令数
// IPC = 退役指令数 / 总周期数
// ============================================================

double PerformanceStats::ipc() const
{
    if (cycles == 0) {
        return 0.0;
    }

    return static_cast<double>(retiredInstructions) /
           static_cast<double>(cycles);
}


// ============================================================
// 7. 下一 PC 预测准确率
// Accuracy = 正确预测次数 / 已解析分支总数
// ============================================================

double PerformanceStats::predictionAccuracy() const
{
    if (branchCount == 0) {
        return 0.0;
    }

    return 100.0 * static_cast<double>(correctPredictions) /
           static_cast<double>(branchCount);
}


// ============================================================
// 8. 分支方向预测准确率
// Direction Accuracy = 方向预测正确次数 / 已解析分支总数
// ============================================================

double PerformanceStats::directionAccuracy() const
{
    if (branchCount == 0) {
        return 0.0;
    }

    return 100.0 * static_cast<double>(correctDirectionPredictions) /
           static_cast<double>(branchCount);
}

} // namespace rv32

