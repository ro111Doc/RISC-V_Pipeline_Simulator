#pragma once

#include <QWidget>
#include <QPaintEvent>

#include <vector>

#include "cpu.h"
#include "statistics.h"

class PipelineWidget : public QWidget
{
    Q_OBJECT

public:

    // 构造函数
    explicit PipelineWidget(
        QWidget* parent = nullptr
    );

    // 更新CPU状态快照
    void updateSnapshot(
        const rv32::CPUSnapshot& snapshot
    );

    // 更新流水线历史时序记录
    void updateHistory(
        const std::vector<rv32::CycleRecord>& history
    );

    // 清空可视化状态
    void clear();

    // 显示四种运行模式的性能对比
    void showComparison(
        const std::vector<rv32::ComparisonResult>& results
    );

protected:

    // Qt绘图事件
    void paintEvent(QPaintEvent* event) override;

private:

    // 最近一次CPU状态快照
    rv32::CPUSnapshot snapshot_;

    // 最近若干周期的流水线记录
    std::vector<rv32::CycleRecord> history_;

    // 四种运行模式的对比结果
    std::vector<rv32::ComparisonResult> comparisons_;

    // 是否显示性能对比视图
    bool comparisonVisible_ = false;

};