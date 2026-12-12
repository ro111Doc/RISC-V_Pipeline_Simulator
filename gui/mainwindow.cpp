#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "pipeline_widget.h"

#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QFont>
#include <QColor>
#include <QTextStream>
#include <QMenu>
#include <QAction>
#include <exception>

using namespace rv32;


// ==================================================
// 1. 构造函数与析构函数
// ==================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    initializeUI();
    initializeTables();
    connectSignals();
    applyStyle();

    ui->sourceEdit->setPlainText(
    "# Independent Instructions\n"
    "addi x1, x0, 10\n"
    "addi x2, x0, 20\n"
    "addi x3, x0, 30\n"
    "addi x4, x0, 40\n"
    "addi x5, x0, 50\n"
    );
    refreshUI();

    appendLog(QStringLiteral("模拟器初始化完成"));
}


MainWindow::~MainWindow()
{
    delete ui;
}


// ==================================================
// 2. 初始化界面
// ==================================================

void MainWindow::initializeUI()
{
    ui->exampleButton->setText("加载示例 ▼");
    pipelineWidget =
        new PipelineWidget(ui->pipelineGroup);

    ui->pipelineLayout->addWidget(pipelineWidget);

    pipelineWidget->setMinimumHeight(320);

    runTimer = new QTimer(this);

    runTimer->setInterval(GUI_INTERVAL_MS);

    ui->modeComboBox->setCurrentIndex(1);

    ui->mainSplitter->setSizes(
        {320, 740, 380}
    );

    ui->mainSplitter->setStretchFactor(0, 2);
    ui->mainSplitter->setStretchFactor(1, 5);
    ui->mainSplitter->setStretchFactor(2, 2);

    QFont codeFont("Consolas", 11);

    ui->sourceEdit->setFont(codeFont);
    ui->logEdit->setFont(QFont("Consolas", 10));

    ui->sourceEdit->setLineWrapMode(
        QPlainTextEdit::NoWrap
    );

    ui->logEdit->setMaximumBlockCount(2000);

    ui->titleLabel->setObjectName("titleLabel");
    ui->statusLabel->setObjectName("statusLabel");
}


// ==================================================
// 3. 初始化表格
// ==================================================

void MainWindow::initializeTables()
{
    auto configureTable = [](
        QTableWidget* table,
        const QStringList& headers,
        int rows
    ) {

        table->setColumnCount(headers.size());

        table->setHorizontalHeaderLabels(headers);

        table->setRowCount(rows);

        table->verticalHeader()->setVisible(false);

        table->horizontalHeader()->setSectionResizeMode(
            QHeaderView::Stretch
        );

        table->setEditTriggers(
            QAbstractItemView::NoEditTriggers
        );

        table->setSelectionBehavior(
            QAbstractItemView::SelectRows
        );

        table->setAlternatingRowColors(true);

        table->verticalHeader()
             ->setDefaultSectionSize(26);
    };

    configureTable(
        ui->machineTable,
        {"PC", "Machine Code", "Assembly"},
        0
    );

    configureTable(
        ui->registerTable,
        {"Register", "HEX", "DEC"},
        REGISTER_COUNT
    );

    configureTable(
        ui->memoryTable,
        {"Address", "HEX", "DEC"},
        16
    );

    configureTable(
        ui->statsTable,
        {"Metric", "Value"},
        12
    );

    ui->machineTable->horizontalHeader()
        ->setSectionResizeMode(
            2, QHeaderView::Stretch
        );

    ui->statsTable->horizontalHeader()
        ->setSectionResizeMode(
            0, QHeaderView::Stretch
        );
}


// ==================================================
// 4. 信号与槽连接
// ==================================================

void MainWindow::connectSignals()
{
    connect(
        ui->openButton,
        &QPushButton::clicked,
        this,
        &MainWindow::openFile
    );

    connect(
        ui->saveButton,
        &QPushButton::clicked,
        this,
        &MainWindow::saveFile
    );

    connect(
        ui->exampleButton,
        &QPushButton::clicked,
        this,
        &MainWindow::loadExample
    );

    connect(
        ui->assembleButton,
        &QPushButton::clicked,
        this,
        &MainWindow::assembleProgram
    );

    connect(
        ui->stepButton,
        &QPushButton::clicked,
        this,
        &MainWindow::stepProgram
    );

    connect(
        ui->runButton,
        &QPushButton::clicked,
        this,
        &MainWindow::runProgram
    );

    connect(
        ui->pauseButton,
        &QPushButton::clicked,
        this,
        &MainWindow::pauseProgram
    );

    connect(
        ui->resetButton,
        &QPushButton::clicked,
        this,
        &MainWindow::resetProgram
    );

    connect(
        ui->compareButton,
        &QPushButton::clicked,
        this,
        &MainWindow::compareModes
    );

    connect(
        ui->memoryRefreshButton,
        &QPushButton::clicked,
        this,
        &MainWindow::refreshMemory
    );

    connect(
        ui->modeComboBox,
        &QComboBox::currentIndexChanged,
        this,
        &MainWindow::onModeChanged
    );

    connect(
        runTimer,
        &QTimer::timeout,
        this,
        &MainWindow::onTimerTick
    );

    // 编辑源代码后必须重新汇编
    connect(
        ui->sourceEdit,
        &QPlainTextEdit::textChanged,
        this,
        [this]() {

            runTimer->stop();

            programLoaded = false;

            refreshButtons();
        }
    );
}


// ==================================================
// 5. 获取运行模式
// ==================================================

RunMode MainWindow::selectedMode() const
{
    switch (ui->modeComboBox->currentIndex()) {

    case 0:
        return RunMode::Baseline;

    case 1:
        return RunMode::Forwarding;

    case 2:
        return RunMode::OneBitPredict;

    case 3:
        return RunMode::TwoBitPredict;

    default:
        return RunMode::Forwarding;
    }
}


// ==================================================
// 6. 汇编与程序装载
// ==================================================

void MainWindow::assembleProgram()
{
    runTimer->stop();

    programLoaded = false;

    currentProgram = assembler.assemble(
        ui->sourceEdit->toPlainText().toStdString()
    );

    if (!currentProgram.success) {

        ui->machineTable->setRowCount(0);

        appendLog(QStringLiteral("汇编失败"));

        for (const auto& error : currentProgram.errors) {

            appendLog(
                QString::fromStdString(error)
            );
        }

        refreshButtons();

        return;
    }

    try {

        cpu.loadProgram(currentProgram.machineCode);

        cpu.setConfig(makeConfig(selectedMode()));

        programLoaded = true;

        ui->logEdit->clear();

        pipelineWidget->clear();

        refreshMachineCode();

        appendLog(
            QStringLiteral("汇编成功，共装载 %1 条机器指令")
                .arg(static_cast<qulonglong>(
                    currentProgram.machineCode.size()
                ))
        );

        refreshUI();
    }

    catch (const std::exception& error) {

        programLoaded = false;

        appendLog(
            QString::fromUtf8(error.what())
        );

        refreshButtons();
    }
}


// ==================================================
// 7. 单周期执行
// ==================================================

void MainWindow::stepProgram()
{
    if (!programLoaded || cpu.isFinished()) {
        return;
    }

    const bool executed = cpu.step();

    const CPUSnapshot snapshot = cpu.getSnapshot();

    if (executed) {

        for (const auto& event :
             snapshot.lastCycle.events) {

            appendLog(
                QStringLiteral("[Cycle %1] %2")
                    .arg(static_cast<qulonglong>(
                        event.cycle
                    ))
                    .arg(QString::fromStdString(
                        event.message
                    ))
            );
        }
    }

    if (cpu.isFaulted()) {

        runTimer->stop();

        appendLog(
            QStringLiteral("运行异常：") +
            QString::fromStdString(
                snapshot.errorMessage
            )
        );
    }

    else if (cpu.isFinished()) {

        runTimer->stop();

        appendLog(
            QStringLiteral("程序执行完成")
        );
    }

    refreshUI();
}


// ==================================================
// 8. 连续运行与暂停
// ==================================================

void MainWindow::runProgram()
{
    if (!programLoaded || cpu.isFinished()) {
        return;
    }

    runTimer->start();

    appendLog(QStringLiteral("开始连续运行"));

    refreshUI();
}


void MainWindow::pauseProgram()
{
    runTimer->stop();

    appendLog(QStringLiteral("程序已暂停"));

    refreshUI();
}


void MainWindow::onTimerTick()
{
    stepProgram();
}


// ==================================================
// 9. CPU复位
// ==================================================

void MainWindow::resetProgram()
{
    runTimer->stop();

    cpu.reset();

    cpu.setConfig(makeConfig(selectedMode()));

    pipelineWidget->clear();

    ui->logEdit->clear();

    appendLog(QStringLiteral("CPU 已复位"));

    refreshUI();
}


// ==================================================
// 10. 切换运行模式
// ==================================================

void MainWindow::onModeChanged(int index)
{
    Q_UNUSED(index);

    resetProgram();

    appendLog(
        QStringLiteral("运行模式：") +
        ui->modeComboBox->currentText()
    );
}


// ==================================================
// 11. 四种运行模式性能对比
// ==================================================

void MainWindow::compareModes()
{
    if (!programLoaded) {
        return;
    }

    runTimer->stop();

    refreshButtons();

    std::vector<ComparisonResult> results;

    std::array<uint32_t, REGISTER_COUNT>
        baselineRegisters{};

    std::vector<uint8_t> baselineMemory;

    uint64_t baselineCycles = 0;

    bool baselineFinished = false;

    try {

        for (int i = 0; i < 4; ++i) {

            RunMode mode = static_cast<RunMode>(i);

            CPU testCPU;

            testCPU.loadProgram(
                currentProgram.machineCode
            );

            testCPU.setConfig(makeConfig(mode));

            testCPU.run();

            ComparisonResult result{};

            result.mode = mode;

            result.stats = testCPU.getStats();

            result.finished =
                testCPU.isFinished() &&
                !testCPU.isFaulted();

            const auto snapshot =
                testCPU.getSnapshot();

            // 对比完整数据存储器
            std::vector<uint8_t> memory;

            memory.reserve(DATA_MEMORY_SIZE);

            for (std::size_t address = 0;
                 address < DATA_MEMORY_SIZE;
                 ++address) {

                memory.push_back(
                    testCPU.readMemoryByte(
                        DATA_MEMORY_BASE +
                        static_cast<uint32_t>(address)
                    )
                );
            }

            if (i == 0) {

                baselineCycles =
                    result.stats.cycles;

                baselineRegisters =
                    snapshot.registers;

                baselineMemory = memory;

                baselineFinished = result.finished;
            }

            result.resultConsistent =
                baselineFinished &&
                result.finished &&
                snapshot.registers ==
                    baselineRegisters &&
                memory == baselineMemory;

            if (result.resultConsistent &&
                result.stats.cycles != 0) {

                result.speedup =
                    static_cast<double>(baselineCycles)
                    /
                    static_cast<double>(
                        result.stats.cycles
                    );
            }

            results.push_back(result);

            appendLog(
                QStringLiteral(
                    "模式 %1：Cycles=%2，CPI=%3，结果一致=%4"
                )
                .arg(ui->modeComboBox->itemText(i))
                .arg(static_cast<qulonglong>(
                    result.stats.cycles
                ))
                .arg(result.stats.cpi(), 0, 'f', 2)
                .arg(result.resultConsistent
                     ? QStringLiteral("是")
                     : QStringLiteral("否"))
            );
        }

        pipelineWidget->showComparison(results);

        appendLog(
            QStringLiteral("四种模式性能对比完成")
        );
    }

    catch (const std::exception& error) {

        appendLog(
            QStringLiteral("对比失败：") +
            QString::fromUtf8(error.what())
        );
    }
}


// ==================================================
// 12. 打开汇编文件
// ==================================================

void MainWindow::openFile()
{
    QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("打开汇编文件"),
        QString(),
        QStringLiteral(
            "Assembly (*.asm *.s);;All Files (*)"
        )
    );

    if (path.isEmpty()) {
        return;
    }

    QFile file(path);

    if (!file.open(
        QIODevice::ReadOnly | QIODevice::Text
    )) {

        QMessageBox::warning(
            this,
            QStringLiteral("错误"),
            QStringLiteral("无法打开文件")
        );

        return;
    }

    ui->sourceEdit->setPlainText(
        QString::fromUtf8(file.readAll())
    );

    appendLog(
        QStringLiteral("已打开文件：") + path
    );
}


// ==================================================
// 13. 保存汇编文件
// ==================================================

void MainWindow::saveFile()
{
    QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("保存汇编文件"),
        QStringLiteral("program.asm"),
        QStringLiteral("Assembly (*.asm *.s)")
    );

    if (path.isEmpty()) {
        return;
    }

    QFile file(path);

    if (!file.open(
        QIODevice::WriteOnly | QIODevice::Text
    )) {

        QMessageBox::warning(
            this,
            QStringLiteral("错误"),
            QStringLiteral("无法保存文件")
        );

        return;
    }

    file.write(
        ui->sourceEdit->toPlainText().toUtf8()
    );

    appendLog(
        QStringLiteral("文件已保存：") + path
    );
}


// ==================================================
// 14. 加载内置示例
// ==================================================


void MainWindow::loadExample()
{
    struct Example
    {
        QString name;
        QString description;
        QString source;
    };

    const std::vector<Example> examples = {
        {QStringLiteral("00 - 八部分综合测试"),
         QStringLiteral("预期：x31=55，Memory[12]=55；四种模式结果一致"),
         QStringLiteral(R"ASM(# Part 1: Independent instructions
addi x1, x0, 10
addi x2, x0, 20
addi x3, x0, 30
addi x4, x0, 40
addi x5, x0, 50
# Part 2: ALU
add x6, x1, x2
sub x7, x5, x2
and x8, x1, x2
or x9, x1, x2
slli x10, x1, 2
slt x11, x1, x2
# Part 3: Memory
sw x5, 0(x0)
lw x12, 0(x0)
addi x13, x0, -1
sb x13, 4(x0)
lb x14, 4(x0)
lbu x15, 4(x0)
# Part 4: RAW
addi x16, x0, 10
addi x17, x16, 20
add x18, x16, x17
sub x19, x18, x16
# Part 5: Load-use
addi x20, x0, 25
sw x20, 8(x0)
lw x21, 8(x0)
add x22, x21, x21
# Part 6: Control hazard
beq x1, x1, branch_target
addi x23, x0, 99
addi x23, x0, 88
branch_target:
addi x24, x0, 100
# Part 7: JAL/JALR
jal x25, function
addi x26, x0, 200
jal x0, function_end
function:
addi x27, x0, 300
jalr x0, 0(x25)
function_end:
addi x28, x0, 400
# Part 8: Loop
addi x29, x0, 1
addi x30, x0, 11
addi x31, x0, 0
sum_loop:
add x31, x31, x29
addi x29, x29, 1
bne x29, x30, sum_loop
sw x31, 12(x0)
)ASM")},


        // 01 基础ADD运算
        {
            "01 - 基础 ADD 运算",
            "预期结果：x3 = 30",
            QStringLiteral(
                "# Basic ADD\n"
                "addi x1, x0, 10\n"
                "addi x2, x0, 20\n"
                "add x3, x1, x2\n"
            )
        },

        // 02 五条独立指令
        {
            "02 - 五条独立指令",
            "预期结果：5条指令，9个周期",
            QStringLiteral(
                "# Independent Instructions\n"
                "addi x1, x0, 10\n"
                "addi x2, x0, 20\n"
                "addi x3, x0, 30\n"
                "addi x4, x0, 40\n"
                "addi x5, x0, 50\n"
            )
        },

        // 03 RAW数据冒险
        {
            "03 - RAW 数据冒险",
            "预期结果：x3 = 40, x4 = 30",
            QStringLiteral(
                "# RAW Data Hazard\n"
                "addi x1, x0, 10\n"
                "addi x2, x1, 20\n"
                "add x3, x1, x2\n"
                "sub x4, x3, x1\n"
            )
        },

        // 04 Load-Use冒险
        {
            "04 - Load-Use 冒险",
            "预期结果：x2 = 25, x3 = 50",
            QStringLiteral(
                "# Load-Use Hazard\n"
                "addi x1, x0, 25\n"
                "sw x1, 0(x0)\n"
                "lw x2, 0(x0)\n"
                "add x3, x2, x2\n"
            )
        },

        // 05 条件分支与冲刷
        {
            "05 - 条件分支与冲刷",
            "预期结果：x3 = 0, x4 = 20",
            QStringLiteral(
                "# Control Hazard\n"
                "addi x1, x0, 10\n"
                "addi x2, x0, 10\n"
                "beq x1, x2, target\n"
                "addi x3, x0, 99\n"
                "target:\n"
                "addi x4, x0, 20\n"
            )
        },

        // 06 JAL与JALR跳转
        {
            "06 - JAL / JALR 跳转",
            "预期结果：x1 = 4, x2 = 20, "
            "x3 = 30, x4 = 40",
            QStringLiteral(
                "# Jump and Link\n"
                "jal x1, func\n"
                "addi x2, x0, 20\n"
                "jal x0, done\n"
                "func:\n"
                "addi x3, x0, 30\n"
                "jalr x0, 0(x1)\n"
                "done:\n"
                "addi x4, x0, 40\n"
            )
        },

        // 07 循环累加求和
        {
            "07 - 循环累加求和",
            "预期结果：x3 = 55, Memory[0] = 55",
            QStringLiteral(
                "# Sum from 1 to 10\n"
                "addi x1, x0, 1\n"
                "addi x2, x0, 11\n"
                "addi x3, x0, 0\n"
                "loop:\n"
                "    add x3, x3, x1\n"
                "    addi x1, x1, 1\n"
                "    bne x1, x2, loop\n"
                "sw x3, 0(x0)\n"
            )
        },

        // 08 综合性能测试
        {
            "08 - 综合性能测试",
            "预期结果：x3 = 1048576, "
            "Memory[4] = 1048576",
            QStringLiteral(
                "# Comprehensive Performance Test\n"
                "addi x1, x0, 0\n"
                "addi x2, x0, 20\n"
                "addi x3, x0, 1\n"
                "loop:\n"
                "    sw x3, 0(x0)\n"
                "    lw x4, 0(x0)\n"
                "    add x3, x4, x4\n"
                "    addi x1, x1, 1\n"
                "    bne x1, x2, loop\n"
                "sw x3, 4(x0)\n"
            )
        }
    };

    QMenu menu(this);

    menu.setStyleSheet(
        "QMenu {"
        "    background-color: #FFFFFF;"
        "    color: #243B55;"
        "    border: 1px solid #CBD5E1;"
        "    padding: 5px;"
        "}"
        "QMenu::item {"
        "    padding: 9px 24px;"
        "}"
        "QMenu::item:selected {"
        "    background-color: #DBEAFE;"
        "    color: #1D4ED8;"
        "}"
    );

    for (const auto& example : examples) {

        QAction* action = menu.addAction(
            example.name
        );

        connect(
            action,
            &QAction::triggered,
            this,
            [this, example]() {

                runTimer->stop();

                programLoaded = false;

                ui->sourceEdit->setPlainText(
                    example.source
                );

                ui->machineTable->setRowCount(0);

                pipelineWidget->clear();

                ui->logEdit->clear();

                appendLog(
                    "已加载示例：" + example.name
                );

                appendLog(example.description);

                appendLog(
                    "请点击汇编按钮开始执行。"
                );

                ui->statusLabel->setText(
                    "示例已加载，等待汇编"
                );

                refreshButtons();
            }
        );
    }

    // 在按钮下方显示菜单
    menu.exec(
        ui->exampleButton->mapToGlobal(
            QPoint(
                0,
                ui->exampleButton->height()
            )
        )
    );
}



// ==================================================
// 15. 刷新机器码表格
// ==================================================

void MainWindow::refreshMachineCode()
{
    const auto& code = currentProgram.machineCode;

    ui->machineTable->setRowCount(
        static_cast<int>(code.size())
    );

    for (std::size_t i = 0; i < code.size(); ++i) {

        int row = static_cast<int>(i);

        uint32_t pc =
            INITIAL_PC +
            static_cast<uint32_t>(
                i * INSTRUCTION_SIZE
            );

        ui->machineTable->setItem(
            row, 0,
            new QTableWidgetItem(toHex(pc))
        );

        ui->machineTable->setItem(
            row, 1,
            new QTableWidgetItem(toHex(code[i]))
        );

        Instruction instruction =
            decodeInstruction(code[i]);

        ui->machineTable->setItem(
            row, 2,
            new QTableWidgetItem(
                QString::fromStdString(
                    disassembleInstruction(instruction)
                )
            )
        );
    }
}


// ==================================================
// 16. 刷新寄存器表格
// ==================================================

void MainWindow::refreshRegisters()
{
    for (int i = 0;
         i < static_cast<int>(REGISTER_COUNT);
         ++i) {

        uint32_t value = cpu.getRegister(
            static_cast<uint8_t>(i)
        );

        ui->registerTable->setItem(
            i, 0,
            new QTableWidgetItem(
                QStringLiteral("x%1").arg(i)
            )
        );

        ui->registerTable->setItem(
            i, 1,
            new QTableWidgetItem(toHex(value))
        );

        ui->registerTable->setItem(
            i, 2,
            new QTableWidgetItem(
                QString::number(value)
            )
        );

        if (value != 0) {

            for (int col = 0; col < 3; ++col) {

                ui->registerTable->item(i, col)
                    ->setBackground(
                        QColor("#24445A")
                    );
            }
        }
    }
}


// ==================================================
// 17. 刷新数据存储器
// ==================================================

void MainWindow::refreshMemory()
{
    bool valid = false;

    uint32_t startAddress =
        ui->memoryAddressEdit->text()
            .trimmed()
            .toUInt(&valid, 0);

    if (!valid || startAddress % 4 != 0) {

        ui->memoryTable->clearContents();

        return;
    }

    for (int i = 0; i < 16; ++i) {

        uint64_t address64 =
            static_cast<uint64_t>(startAddress)
            +
            static_cast<uint64_t>(i) * 4;

        QString addressText = "--";
        QString hexValue = "--";
        QString decValue = "--";

        if (address64 <= 0xFFFFFFFFULL) {

            uint32_t address =
                static_cast<uint32_t>(address64);

            addressText = toHex(address);

            try {

                uint32_t value =
                    cpu.readMemoryWord(address);

                hexValue = toHex(value);

                decValue = QString::number(value);
            }

            catch (const std::exception&) {
                // 超出存储器范围时显示 --
            }
        }

        ui->memoryTable->setItem(
            i, 0,
            new QTableWidgetItem(addressText)
        );

        ui->memoryTable->setItem(
            i, 1,
            new QTableWidgetItem(hexValue)
        );

        ui->memoryTable->setItem(
            i, 2,
            new QTableWidgetItem(decValue)
        );
    }
}


// ==================================================
// 18. 刷新性能统计
// ==================================================

void MainWindow::refreshStatistics()
{
    const PerformanceStats& stats = cpu.getStats();

    auto setMetric = [this](
        int row,
        const QString& name,
        const QString& value
    ) {

        ui->statsTable->setItem(
            row, 0,
            new QTableWidgetItem(name)
        );

        ui->statsTable->setItem(
            row, 1,
            new QTableWidgetItem(value)
        );
    };

    setMetric(
        0, "Cycles",
        QString::number(stats.cycles)
    );

    setMetric(
        1, "Retired",
        QString::number(stats.retiredInstructions)
    );

    setMetric(
        2, "CPI",
        QString::number(stats.cpi(), 'f', 2)
    );

    setMetric(
        3, "IPC",
        QString::number(stats.ipc(), 'f', 2)
    );

    setMetric(
        4, "Stall Cycles",
        QString::number(stats.stallCycles)
    );

    setMetric(
        5, "Data Hazards",
        QString::number(stats.dataHazards)
    );

    setMetric(
        6, "Load-Use Stalls",
        QString::number(stats.loadUseStalls)
    );

    setMetric(
        7, "Forwarding",
        QString::number(stats.forwardingCount)
    );

    setMetric(
        8, "Flush Count",
        QString::number(stats.flushCount)
    );

    setMetric(
        9, "Branches",
        QString::number(stats.branchCount)
    );

    setMetric(
        10, "Mispredictions",
        QString::number(stats.wrongPredictions)
    );

    setMetric(
        11, "Prediction Accuracy",

        stats.branchCount == 0
            ? QString("--")
            : QString::number(
                stats.predictionAccuracy(),
                'f', 2
              ) + "%"
    );
}


// ==================================================
// 19. 刷新流水线可视化
// ==================================================

void MainWindow::refreshPipeline()
{
    pipelineWidget->updateSnapshot(
        cpu.getSnapshot()
    );

    pipelineWidget->updateHistory(
        cpu.getHistory()
    );
}


// ==================================================
// 20. 刷新按钮状态
// ==================================================

void MainWindow::refreshButtons()
{
    bool running = runTimer->isActive();

    bool executable =
        programLoaded &&
        !cpu.isFinished() &&
        !cpu.isFaulted();

    ui->stepButton->setEnabled(
        executable && !running
    );

    ui->runButton->setEnabled(
        executable && !running
    );

    ui->pauseButton->setEnabled(running);

    ui->resetButton->setEnabled(programLoaded);

    ui->compareButton->setEnabled(
        programLoaded && !running
    );

    ui->assembleButton->setEnabled(!running);

    ui->modeComboBox->setEnabled(!running);

    ui->openButton->setEnabled(!running);

    ui->exampleButton->setEnabled(!running);

    ui->sourceEdit->setReadOnly(running);
}


// ==================================================
// 21. 统一刷新界面
// ==================================================

void MainWindow::refreshUI()
{
    refreshRegisters();

    refreshMemory();

    refreshStatistics();

    refreshPipeline();

    refreshButtons();

    const CPUSnapshot snapshot =
        cpu.getSnapshot();

    QString state = QStringLiteral("就绪");

    if (snapshot.faulted) {

        state = QStringLiteral("运行异常");
    }

    else if (programLoaded && snapshot.finished) {

        state = QStringLiteral("执行完成");
    }

    else if (runTimer->isActive()) {

        state = QStringLiteral("运行中");
    }

    else if (snapshot.cycle > 0) {

        state = QStringLiteral("暂停");
    }

    ui->statusLabel->setText(
        QStringLiteral(
            "%1  |  Cycle: %2  |  PC: %3  |  Mode: %4"
        )
        .arg(state)
        .arg(static_cast<qulonglong>(
            snapshot.cycle
        ))
        .arg(toHex(snapshot.pc))
        .arg(ui->modeComboBox->currentText())
    );

    // 高亮下一次取指地址
    ui->machineTable->clearSelection();

    if (snapshot.pc >= INITIAL_PC &&
        (snapshot.pc - INITIAL_PC)
            % INSTRUCTION_SIZE == 0) {

        uint32_t row =
            (snapshot.pc - INITIAL_PC)
            / INSTRUCTION_SIZE;

        if (row < static_cast<uint32_t>(
            ui->machineTable->rowCount()
        )) {

            ui->machineTable->selectRow(
                static_cast<int>(row)
            );
        }
    }
}


// ==================================================
// 22. 日志与十六进制格式化
// ==================================================

void MainWindow::appendLog(
    const QString& message)
{
    ui->logEdit->appendPlainText(message);
}


QString MainWindow::toHex(
    uint32_t value) const
{
    return QStringLiteral("0x") +
           QStringLiteral("%1")
               .arg(value, 8, 16, QChar('0'))
               .toUpper();
}


// ==================================================
// 23. 界面样式
// ==================================================

void MainWindow::applyStyle()
{
    setStyleSheet(R"(

        QMainWindow, QWidget {
            background-color: #101827;
            color: #E2E8F0;
            font-family: "Microsoft YaHei";
            font-size: 12px;
        }

        QLabel#titleLabel {
            font-size: 25px;
            font-weight: bold;
            color: #93C5FD;
            padding: 12px;
        }

        QLabel#statusLabel {
            background-color: #172438;
            color: #93C5FD;
            border: 1px solid #334155;
            border-radius: 5px;
            padding: 9px;
            font-family: "Consolas";
        }

        QGroupBox {
            background-color: #172438;
            border: 1px solid #334155;
            border-radius: 7px;
            margin-top: 14px;
            padding-top: 10px;
            font-weight: bold;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
            color: #93C5FD;
        }

        QPushButton {
            background-color: #243B55;
            color: #E2E8F0;
            border: 1px solid #3B526D;
            border-radius: 5px;
            padding: 8px 12px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #34587B;
            border-color: #60A5FA;
        }

        QPushButton:pressed {
            background-color: #1D4ED8;
        }

        QPushButton:disabled {
            background-color: #1B2636;
            color: #64748B;
            border-color: #293548;
        }

        QPushButton#assembleButton {
            background-color: #2563EB;
        }

        QPushButton#runButton:enabled {
            background-color: #16734C;
        }

        QPushButton#pauseButton:enabled {
            background-color: #9A6700;
        }

        QPushButton#compareButton:enabled {
            background-color: #5B4194;
        }

        QPlainTextEdit, QLineEdit {
            background-color: #0D1523;
            color: #D8E7F8;
            border: 1px solid #334155;
            border-radius: 4px;
            padding: 6px;
            selection-background-color: #2563EB;
        }

        QTableWidget {
            background-color: #101827;
            alternate-background-color: #192639;
            color: #E2E8F0;
            gridline-color: #29384D;
            border: 1px solid #334155;
            border-radius: 4px;
            selection-background-color: #245D91;
            selection-color: white;
            font-family: "Consolas";
        }

        QHeaderView::section {
            background-color: #243B55;
            color: #BFDBFE;
            border: none;
            border-right: 1px solid #334155;
            padding: 7px;
            font-weight: bold;
        }

        QComboBox {
            background-color: #243B55;
            border: 1px solid #475569;
            border-radius: 5px;
            padding: 7px;
            min-width: 130px;
        }

        QComboBox QAbstractItemView {
            background-color: #172438;
            selection-background-color: #2563EB;
        }

        QTabWidget::pane {
            border: 1px solid #334155;
        }

        QTabBar::tab {
            background-color: #172438;
            padding: 8px 14px;
            border: 1px solid #334155;
        }

        QTabBar::tab:selected {
            background-color: #243B55;
            color: #93C5FD;
        }

        QSplitter::handle {
            background-color: #334155;
            width: 4px;
        }

        QScrollBar:vertical {
            background-color: #101827;
            width: 9px;
        }

        QScrollBar::handle:vertical {
            background-color: #475569;
            border-radius: 4px;
            min-height: 25px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }

    )");
}
