#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QString>

#include "cpu.h"
#include "assembler.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class PipelineWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:

    explicit MainWindow(QWidget* parent = nullptr);

    ~MainWindow() override;

private:

    Ui::MainWindow* ui;

    // 核心模拟器
    rv32::CPU cpu;
    rv32::Assembler assembler;

    // 流水线可视化组件
    PipelineWidget* pipelineWidget = nullptr;

    // 自动运行定时器
    QTimer* runTimer = nullptr;

    // 当前装载的程序
    rv32::AssemblyResult currentProgram;

    bool programLoaded = false;

    // 界面初始化
    void initializeUI();
    void initializeTables();
    void connectSignals();
    void applyStyle();

    // 程序控制
    void assembleProgram();
    void stepProgram();
    void runProgram();
    void pauseProgram();
    void resetProgram();
    void compareModes();

    // 文件操作
    void openFile();
    void saveFile();
    void loadExample();

    // 界面刷新
    void refreshUI();
    void refreshRegisters();
    void refreshMemory();
    void refreshStatistics();
    void refreshMachineCode();
    void refreshPipeline();
    void refreshButtons();

    // 日志输出
    void appendLog(const QString& message);

    // 获取当前运行模式
    rv32::RunMode selectedMode() const;

    // 格式化32位十六进制数据
    QString toHex(uint32_t value) const;

private slots:

    void onTimerTick();
    void onModeChanged(int index);
};
