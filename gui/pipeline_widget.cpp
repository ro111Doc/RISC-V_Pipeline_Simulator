#include "pipeline_widget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QColor>
#include <QFont>
#include <QString>
#include <QStringList>
#include <QFontMetrics>

#include <algorithm>

PipelineWidget::PipelineWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(620, 360);
    setAutoFillBackground(true);
}

void PipelineWidget::updateSnapshot(const rv32::CPUSnapshot& snapshot)
{
    snapshot_ = snapshot;
    comparisonVisible_ = false;
    update();
}

void PipelineWidget::updateHistory(const std::vector<rv32::CycleRecord>& history)
{
    history_ = history;
    comparisonVisible_ = false;
    update();
}

void PipelineWidget::clear()
{
    snapshot_ = rv32::CPUSnapshot{};
    history_.clear();
    comparisons_.clear();
    comparisonVisible_ = false;
    update();
}

void PipelineWidget::showComparison(
    const std::vector<rv32::ComparisonResult>& results)
{
    comparisons_ = results;
    comparisonVisible_ = true;
    update();
}

void PipelineWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor(248, 249, 252));

    QFont heading = p.font();
    heading.setBold(true);
    heading.setPointSize(12);
    p.setFont(heading);
    p.setPen(QColor(35, 42, 55));

    if (comparisonVisible_) {
        p.drawText(20, 28, QStringLiteral("四种运行模式性能对比"));
        int y = 58;
        p.setFont(QFont(p.font().family(), 9));
        const QStringList names = {"Baseline", "Forwarding", "1-bit", "2-bit"};
        for (const auto& item : comparisons_) {
            const QString line =
                QString("%1  Cycles=%2  Retired=%3  CPI=%4  IPC=%5  Speedup=%6")
                    .arg(names.value(static_cast<int>(item.mode)))
                    .arg(static_cast<qulonglong>(item.stats.cycles))
                    .arg(static_cast<qulonglong>(item.stats.retiredInstructions))
                    .arg(item.stats.cpi(), 0, 'f', 3)
                    .arg(item.stats.ipc(), 0, 'f', 3)
                    .arg(item.resultConsistent ? QString::number(item.speedup, 'f', 3) : QString("--"));
            p.drawText(20, y, line);
            p.drawText(20, y + 18, QStringLiteral("结果：%1  |  预测准确率：%2  |  暂停：%3")
                .arg(!item.finished ? QStringLiteral("未完成") : item.resultConsistent ? QStringLiteral("一致") : QStringLiteral("不一致"))
                .arg(item.stats.branchCount ? QString::number(item.stats.predictionAccuracy(), 'f', 2) + "%" : "--")
                .arg(static_cast<qulonglong>(item.stats.stallCycles)));
            y += 55;
        }
        return;
    }

    p.drawText(20, 26, QString("五级流水线状态    Cycle: %1    PC: 0x%2")
        .arg(static_cast<qulonglong>(snapshot_.cycle))
        .arg(snapshot_.pc, 8, 16, QLatin1Char('0')));

    const QStringList stageNames = {
        "IF", "ID", "EX", "MEM", "WB"
    };

    const int left = 20;
    const int top = 54;
    const int labelWidth = 48;
    const int cellWidth = std::max(74, (width() - left - labelWidth - 30) / 6);
    const int rowHeight = 42;

    p.setFont(QFont(p.font().family(), 9, QFont::DemiBold));
    p.drawText(left + labelWidth, top - 10, "最近周期流水线记录");

    const std::size_t count = std::min<std::size_t>(6, history_.size());
    const std::size_t start = history_.size() - count;

    for (std::size_t col = 0; col < count; ++col) {
        const auto& cycle = history_[start + col];
        const int x = left + labelWidth + static_cast<int>(col) * cellWidth;
        p.setPen(QColor(90, 98, 112));
        p.drawText(x + 4, top + 12,
                   QString("C%1").arg(static_cast<qulonglong>(cycle.cycle)));
    }

    for (int row = 0; row < 5; ++row) {
        const int y = top + 22 + row * rowHeight;
        p.setPen(QColor(50, 58, 72));
        p.drawText(left, y + 19, stageNames[row]);

        for (std::size_t col = 0; col < count; ++col) {
            const auto& stage = history_[start + col].stages[
                static_cast<std::size_t>(row)];
            const int x = left + labelWidth + static_cast<int>(col) * cellWidth;
            QRect cell(x, y, cellWidth - 5, 30);

            QColor fill = stage.valid
                ? QColor(194, 222, 250)
                : QColor(232, 235, 240);
            if (stage.status == rv32::StageStatus::Stalled)
                fill = QColor(255, 226, 170);
            else if (stage.status == rv32::StageStatus::Bubble)
                fill = QColor(148, 163, 184);
            else if (stage.status == rv32::StageStatus::Flushed)
                fill = QColor(246, 205, 205);

            p.fillRect(cell, fill);
            p.setPen(QColor(75, 82, 95));
            p.drawRect(cell);

            if (stage.valid) {
                p.drawText(cell, Qt::AlignCenter,
                    QString("I%1\n%2")
                        .arg(static_cast<qulonglong>(stage.instructionId))
                        .arg(QString::fromStdString(rv32::disassembleInstruction(rv32::decodeInstruction(stage.raw))).section(' ', 0, 0)));
            } else {
                p.drawText(cell, Qt::AlignCenter, stage.status == rv32::StageStatus::Bubble ? "Bubble" : stage.status == rv32::StageStatus::Stalled ? "Stall" : "-");
            }
        }
    }

    const int statsY = top + 22 + 5 * rowHeight + 18;
    p.setPen(QColor(35, 42, 55));
    p.setFont(QFont(p.font().family(), 9));
    p.drawText(left, statsY,
        QString("Retired: %1    CPI: %2    IPC: %3    Stalls: %4    Forwarding: %5")
            .arg(static_cast<qulonglong>(snapshot_.stats.retiredInstructions))
            .arg(snapshot_.stats.cpi(), 0, 'f', 3)
            .arg(snapshot_.stats.ipc(), 0, 'f', 3)
            .arg(static_cast<qulonglong>(snapshot_.stats.stallCycles))
            .arg(static_cast<qulonglong>(snapshot_.stats.forwardingCount)));

    if (snapshot_.faulted) {
        p.setPen(QColor(180, 35, 35));
        p.drawText(left, statsY + 28,
                   QString("CPU Fault: %1").arg(QString::fromStdString(snapshot_.errorMessage)));
    } else if (snapshot_.finished) {
        p.setPen(QColor(30, 130, 75));
        p.drawText(left, statsY + 28, QStringLiteral("程序执行完成"));
    }
}
