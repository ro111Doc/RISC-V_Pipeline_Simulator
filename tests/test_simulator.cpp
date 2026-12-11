#include "assembler.h"
#include "cpu.h"
#include "branch_predictor.h"
#include "hazard_unit.h"
#include "instruction.h"
#include "pipeline.h"
#include "statistics.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace rv32;

namespace {

// ============================================================
// 1. 测试计数与断言工具
// ============================================================

int passCount = 0;
int failCount = 0;

void check(bool condition, const std::string& title)
{
    if (condition) {
        ++passCount;
        std::cout << "[PASS] " << title << "\n";
    }
    else {
        ++failCount;
        std::cout << "[FAIL] " << title << "\n";
    }
}

std::string hex(uint32_t value)
{
    static const char* digits = "0123456789ABCDEF";

    std::string text = "0x";

    for (int shift = 28; shift >= 0; shift -= 4) {
        text.push_back(digits[(value >> shift) & 0xFu]);
    }

    return text;
}

void checkU32(
    const std::string& title,
    uint32_t actual,
    uint32_t expected)
{
    if (actual == expected) {
        ++passCount;
        std::cout << "[PASS] " << title << "\n";
    }
    else {
        ++failCount;
        std::cout << "[FAIL] " << title
                  << "  expected=" << hex(expected)
                  << " actual=" << hex(actual) << "\n";
    }
}

void checkU64(
    const std::string& title,
    uint64_t actual,
    uint64_t expected)
{
    if (actual == expected) {
        ++passCount;
        std::cout << "[PASS] " << title << "\n";
    }
    else {
        ++failCount;
        std::cout << "[FAIL] " << title
                  << "  expected=" << expected
                  << " actual=" << actual << "\n";
    }
}

bool nearlyEqual(double a, double b)
{
    return std::fabs(a - b) < 1e-9;
}

// ============================================================
// 2. 测试用例解析
// ============================================================

struct TestCase {
    std::string name;
    std::string source;
};

std::string trimText(const std::string& text)
{
    std::string::size_type first =
        text.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return "";
    }

    std::string::size_type last =
        text.find_last_not_of(" \t\r\n");

    return text.substr(first, last - first + 1);
}

std::vector<TestCase> loadCases(
    const std::string& path,
    const std::string& tag)
{
    std::vector<TestCase> cases;

    std::ifstream stream(path);

    if (!stream) {
        return cases;
    }

    const std::string beginPrefix =
        "# ===== " + tag + ": ";

    const std::string endMarker =
        "# ===== END " + tag + " =====";

    std::string line;
    TestCase current;
    bool inside = false;

    while (std::getline(stream, line)) {

        std::string raw = line;

        if (!raw.empty() && raw.back() == '\r') {
            raw.pop_back();
        }

        const std::string text = trimText(raw);

        if (!inside) {

            if (text.rfind(beginPrefix, 0) == 0) {

                std::string rest =
                    text.substr(beginPrefix.size());

                const std::string::size_type pos =
                    rest.find(" =====");

                if (pos != std::string::npos) {
                    rest = rest.substr(0, pos);
                }

                current.name = trimText(rest);
                current.source.clear();
                inside = true;
            }
        }
        else {

            if (text == endMarker) {
                cases.push_back(current);
                inside = false;
            }
            else {
                current.source += raw + "\n";
            }
        }
    }

    return cases;
}

// ============================================================
// 3. 运行封装
// ============================================================

using Setup = std::function<void(CPU&)>;

struct RunResult {
    bool assembled = false;
    bool finished = false;
    bool faulted = false;
    std::string error;

    PerformanceStats stats;

    std::array<uint32_t, REGISTER_COUNT> registers{};

    CPU cpu;
};

RunResult runMachineCode(
    const std::vector<uint32_t>& machineCode,
    RunMode mode,
    const Setup& setup = Setup())
{
    RunResult result;

    result.cpu.setConfig(makeConfig(mode));

    result.cpu.loadProgram(machineCode);

    if (setup) {
        setup(result.cpu);
    }

    result.cpu.run();

    result.assembled = true;
    result.finished = result.cpu.isFinished();
    result.faulted = result.cpu.isFaulted();
    result.error = result.cpu.getSnapshot().errorMessage;
    result.stats = result.cpu.getStats();

    for (uint8_t index = 0; index < REGISTER_COUNT; ++index) {
        result.registers[index] = result.cpu.getRegister(index);
    }

    return result;
}

RunResult runAssembly(
    const std::string& source,
    RunMode mode,
    const Setup& setup = Setup())
{
    Assembler assembler;

    const AssemblyResult assembled =
        assembler.assemble(source);

    if (!assembled.success) {

        RunResult result;
        result.assembled = false;
        result.error = assembled.errors.empty()
            ? "assembly failed"
            : assembled.errors.front();

        return result;
    }

    return runMachineCode(assembled.machineCode, mode, setup);
}

std::map<std::string, TestCase> gCases;
std::map<std::string, TestCase> gDemos;

const TestCase& getCase(const std::string& name)
{
    static const TestCase empty{ "", "" };

    const auto it = gCases.find(name);

    if (it == gCases.end()) {
        return empty;
    }

    return it->second;
}

RunResult runCase(
    const std::string& name,
    RunMode mode,
    const Setup& setup = Setup())
{
    const TestCase& item = getCase(name);

    if (item.name.empty()) {
        RunResult result;
        result.error = "test case not found: " + name;
        return result;
    }

    return runAssembly(item.source, mode, setup);
}

// ============================================================
// 4. 各测试项
// ============================================================

void testAcceptance()
{
    std::cout << "\n--- I01 成员A整机验收程序 ---\n";

    const std::array<uint32_t, REGISTER_COUNT> expected = {
        0u, 10u, 20u, 30u, 40u, 50u, 30u, 30u,
        0u, 30u, 40u, 1u, 50u, 0xFFFFFFFFu, 0xFFFFFFFFu, 255u,
        10u, 30u, 40u, 30u, 25u, 25u, 50u, 0u,
        100u, 120u, 200u, 300u, 400u, 11u, 11u, 55u
    };

    const RunMode modes[4] = {
        RunMode::Baseline,
        RunMode::Forwarding,
        RunMode::OneBitPredict,
        RunMode::TwoBitPredict
    };

    RunResult runs[4];

    for (int index = 0; index < 4; ++index) {

        runs[index] = runCase("I01_ACCEPTANCE", modes[index]);

        check(runs[index].assembled && runs[index].finished,
            "I01 模式" + std::to_string(index) + " 正常运行结束");

        check(!runs[index].faulted,
            "I01 模式" + std::to_string(index) + " 无异常");
    }

    for (unsigned reg = 0; reg < REGISTER_COUNT; ++reg) {

        checkU32("I01 x" + std::to_string(reg),
            runs[0].registers[reg], expected[reg]);
    }

    bool sameRegisters = true;

    for (int index = 1; index < 4; ++index) {

        for (unsigned reg = 0; reg < REGISTER_COUNT; ++reg) {

            if (runs[index].registers[reg] !=
                runs[0].registers[reg]) {

                sameRegisters = false;
            }
        }
    }

    check(sameRegisters, "I01 四模式寄存器结果一致");

    checkU32("I01 Memory[0]",
        runs[0].cpu.readMemoryWord(0x00u), 50u);

    checkU32("I01 Memory[4]",
        runs[0].cpu.readMemoryWord(0x04u), 255u);

    checkU32("I01 Memory[8]",
        runs[0].cpu.readMemoryWord(0x08u), 25u);

    checkU32("I01 Memory[12]",
        runs[0].cpu.readMemoryWord(0x0Cu), 55u);

    bool sameStats = true;

    for (int index = 0; index < 4; ++index) {

        if (runs[index].stats.branchCount != 11 ||
            runs[index].stats.retiredInstructions != 67) {

            sameStats = false;
        }
    }

    check(sameStats, "I01 四模式分支数11与完成指令数67");

    check(runs[0].stats.cycles > runs[1].stats.cycles,
        "I01 前递模式快于基准模式");

    check(runs[1].stats.cycles > runs[3].stats.cycles,
        "I01 动态预测快于纯前递模式");

    std::cout << "I01 周期数: Baseline=" << runs[0].stats.cycles
              << "  Forwarding=" << runs[1].stats.cycles
              << "  OneBit=" << runs[2].stats.cycles
              << "  TwoBit=" << runs[3].stats.cycles << "\n";
}

void testArithmetic()
{
    std::cout << "\n--- T01 基础算术指令 ---\n";

    RunResult r = runCase("T01_ARITH", RunMode::TwoBitPredict);

    check(r.assembled && r.finished,
        "T01 程序汇编并运行结束");

    checkU32("T01 add", r.registers[3], 32u);
    checkU32("T01 sub", r.registers[4], 18u);
    checkU32("T01 and", r.registers[5], 1u);
    checkU32("T01 or", r.registers[6], 31u);
    checkU32("T01 xor", r.registers[7], 30u);
    checkU32("T01 sll", r.registers[8], 56u);
    checkU32("T01 srl", r.registers[10], 7u);
    checkU32("T01 sra", r.registers[12], 0xFFFFFFFFu);
    checkU32("T01 slt", r.registers[13], 1u);
    checkU32("T01 sltu", r.registers[14], 0u);
}

void testImmediate()
{
    std::cout << "\n--- T02 立即数与符号扩展 ---\n";

    RunResult r = runCase("T02_IMM", RunMode::TwoBitPredict);

    check(r.assembled && r.finished,
        "T02 程序汇编并运行结束");

    checkU32("T02 addi -1", r.registers[1], 0xFFFFFFFFu);
    checkU32("T02 addi 2047", r.registers[2], 2047u);
    checkU32("T02 addi -2048", r.registers[3], 0xFFFFF800u);
    checkU32("T02 slti", r.registers[4], 1u);
    checkU32("T02 sltiu", r.registers[5], 0u);
    checkU32("T02 xori", r.registers[6], 0xFFFFFFFFu);
    checkU32("T02 andi", r.registers[7], 0x7FFu);
    checkU32("T02 ori", r.registers[8], 0x400u);
    checkU32("T02 srai", r.registers[10], 0xFFFFFF80u);
    checkU32("T02 srli", r.registers[11], 0x0FFFFFFFu);
    checkU32("T02 lui", r.registers[12], 0x12345000u);
}

void testMemory()
{
    std::cout << "\n--- T03 字节、半字、字访存 ---\n";

    RunResult r = runCase("T03_MEMORY", RunMode::TwoBitPredict);

    check(r.assembled && r.finished,
        "T03 程序汇编并运行结束");

    checkU32("T03 sw/lw", r.registers[3], 0x12345678u);
    checkU32("T03 lb 正数", r.registers[4], 0x00000078u);
    checkU32("T03 lbu", r.registers[5], 0x00000078u);
    checkU32("T03 lb 符号扩展", r.registers[6], 0x00000012u);
    checkU32("T03 lh", r.registers[7], 0x00005678u);
    checkU32("T03 lhu", r.registers[8], 0x00001234u);
    checkU32("T03 sb", r.registers[10], 0xAABBCC00u);
    checkU32("T03 sh", r.registers[11], 0x0000CC00u);

    checkU32("T03 Memory[0x100]",
        r.cpu.readMemoryWord(0x100), 0x12345678u);
}

void testZeroRegister()
{
    std::cout << "\n--- T04 x0 保护 ---\n";

    RunResult r = runCase("T04_X0", RunMode::TwoBitPredict);

    check(r.assembled && r.finished,
        "T04 程序汇编并运行结束");

    checkU32("T04 x0 始终为 0", r.registers[0], 0u);
    checkU32("T04 addi x0 无效", r.registers[1], 0u);
    checkU32("T04 x2", r.registers[2], 5u);
    checkU32("T04 add x0 无效", r.registers[3], 0u);
    checkU32("T04 Memory[0]", r.cpu.readMemoryWord(0), 0u);
}

void testNoHazard()
{
    std::cout << "\n--- T05 无冒险流水线 ---\n";

    RunResult r = runCase("T05_NO_HAZARD", RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T05 程序汇编并运行结束");

    checkU64("T05 5条指令执行9周期", r.stats.cycles, 9u);
    checkU64("T05 完成指令数", r.stats.retiredInstructions, 5u);
    checkU64("T05 无停顿", r.stats.stallCycles, 0u);
    checkU64("T05 无冲刷", r.stats.flushCount, 0u);
    checkU32("T05 x5", r.registers[5], 5u);
}

void testRawForwarding()
{
    std::cout << "\n--- T06 RAW 数据前递 ---\n";

    RunResult fwd = runCase("T06_RAW_FORWARDING",
        RunMode::Forwarding);

    check(fwd.assembled && fwd.finished,
        "T06 前递模式运行结束");

    checkU32("T06 前递模式 x1", fwd.registers[1], 10u);
    checkU32("T06 前递模式 x2", fwd.registers[2], 20u);
    checkU32("T06 前递模式 x3", fwd.registers[3], 10u);

    checkU64("T06 前递模式无数据停顿",
        fwd.stats.stallCycles, 0u);

    checkU64("T06 前递模式执行7周期",
        fwd.stats.cycles, 7u);

    check(fwd.stats.forwardingCount >= 4,
        "T06 前递次数不少于 4");

    RunResult base = runCase("T06_RAW_FORWARDING",
        RunMode::Baseline);

    check(base.assembled && base.finished,
        "T06 无前递模式运行结束");

    checkU32("T06 无前递模式 x1", base.registers[1], 10u);
    checkU32("T06 无前递模式 x2", base.registers[2], 20u);
    checkU32("T06 无前递模式 x3", base.registers[3], 10u);

    checkU64("T06 无前递模式停顿4周期",
        base.stats.stallCycles, 4u);

    checkU64("T06 无前递模式执行11周期",
        base.stats.cycles, 11u);
}

void testForwardPriority()
{
    std::cout << "\n--- T07 多重前递优先级 ---\n";

    RunResult r = runCase("T07_FORWARD_PRIORITY",
        RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T07 程序汇编并运行结束");

    checkU32("T07 x1", r.registers[1], 30u);
    checkU32("T07 x2 使用最新结果", r.registers[2], 60u);
    checkU64("T07 无数据停顿", r.stats.stallCycles, 0u);
}

void testLoadUse()
{
    std::cout << "\n--- T08 Load-use 冒险 ---\n";

    RunResult r = runCase("T08_LOAD_USE",
        RunMode::Forwarding,
        [](CPU& cpu) { cpu.writeMemoryWord(0, 15); });

    check(r.assembled && r.finished,
        "T08 程序汇编并运行结束");

    checkU32("T08 x1", r.registers[1], 15u);
    checkU32("T08 x2", r.registers[2], 30u);

    checkU64("T08 停顿1周期", r.stats.stallCycles, 1u);
    checkU64("T08 Load-use 次数", r.stats.loadUseStalls, 1u);
    checkU64("T08 执行7周期", r.stats.cycles, 7u);
    checkU64("T08 不产生控制冲刷", r.stats.flushCount, 0u);
}

void testStoreForwarding()
{
    std::cout << "\n--- T09 Store 数据前递 ---\n";

    RunResult r = runCase("T09_STORE_FORWARDING",
        RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T09 程序汇编并运行结束");

    checkU32("T09 Memory[0]", r.cpu.readMemoryWord(0), 42u);
    checkU32("T09 x1", r.registers[1], 42u);
    checkU64("T09 无数据停顿", r.stats.stallCycles, 0u);
}

void testBranchFlush()
{
    std::cout << "\n--- T10 条件分支冲刷 ---\n";

    RunResult r = runCase("T10_BRANCH_FLUSH",
        RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T10 程序汇编并运行结束");

    checkU32("T10 x1", r.registers[1], 10u);
    checkU32("T10 x2", r.registers[2], 10u);
    checkU32("T10 错误路径 ADDI 无副作用",
        r.registers[3], 0u);
    checkU32("T10 x4", r.registers[4], 20u);

    checkU32("T10 错误路径 SW 无副作用",
        r.cpu.readMemoryWord(0), 0u);

    checkU64("T10 冲刷次数", r.stats.flushCount, 1u);
    checkU64("T10 冲刷指令数",
        r.stats.flushedInstructions, 2u);
    checkU64("T10 条件分支数", r.stats.branchCount, 1u);
    checkU64("T10 静态预测错误次数",
        r.stats.wrongPredictions, 1u);
}

void testJump()
{
    std::cout << "\n--- T11 JAL / JALR ---\n";

    RunResult r = runCase("T11_JUMP", RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T11 程序汇编并运行结束");

    checkU32("T11 JAL 链接地址", r.registers[1], 4u);
    checkU32("T11 返回后执行", r.registers[2], 99u);
    checkU32("T11 函数体执行", r.registers[3], 7u);
    checkU32("T11 JALR 链接地址", r.registers[4], 20u);
    checkU32("T11 跳转后继续执行", r.registers[5], 5u);

    check(r.stats.flushCount >= 2,
        "T11 JAL 与 JALR 均产生控制冲刷");
}

void testLoopSum(uint64_t& baselineCycles,
                 uint64_t& forwardingCycles,
                 uint64_t& oneBitCycles,
                 uint64_t& twoBitCycles)
{
    std::cout << "\n--- T12 循环累加 ---\n";

    RunResult r = runCase("T12_LOOP_SUM",
        RunMode::TwoBitPredict);

    check(r.assembled && r.finished,
        "T12 程序汇编并运行结束");

    checkU32("T12 循环变量终值", r.registers[1], 11u);
    checkU32("T12 循环上界", r.registers[2], 11u);
    checkU32("T12 累加结果", r.registers[3], 55u);
    checkU32("T12 Memory[0]",
        r.cpu.readMemoryWord(0), 55u);

    checkU64("T12 完成指令数",
        r.stats.retiredInstructions, 34u);
    checkU64("T12 条件分支数", r.stats.branchCount, 10u);

    RunResult base = runCase("T12_LOOP_SUM",
        RunMode::Baseline);
    RunResult fwd = runCase("T12_LOOP_SUM",
        RunMode::Forwarding);
    RunResult one = runCase("T12_LOOP_SUM",
        RunMode::OneBitPredict);

    baselineCycles = base.stats.cycles;
    forwardingCycles = fwd.stats.cycles;
    oneBitCycles = one.stats.cycles;
    twoBitCycles = r.stats.cycles;

    check(base.finished && fwd.finished && one.finished,
        "T12 其余三种模式正常运行结束");
}

void testPredictor()
{
    std::cout << "\n--- T13 动态分支预测 ---\n";

    RunResult one = runCase("T12_LOOP_SUM",
        RunMode::OneBitPredict);

    check(one.assembled && one.finished,
        "T13 一位预测模式运行结束");

    checkU64("T13 一位预测方向正确次数",
        one.stats.correctDirectionPredictions, 8u);
    checkU64("T13 一位预测失败次数",
        one.stats.wrongPredictions, 2u);

    const CPUSnapshot oneShot = one.cpu.getSnapshot();

    // bne 位于第6条指令，PC = 20，索引 = (20 >> 2) % 64 = 5
    const BHTEntry& oneEntry = oneShot.bht[5];

    check(oneEntry.valid && oneEntry.tag == 20u,
        "T13 一位预测 BHT 表项已训练");

    check(oneEntry.counter <= 1,
        "T13 一位预测计数器取值合法");

    RunResult two = runCase("T12_LOOP_SUM",
        RunMode::TwoBitPredict);

    const CPUSnapshot twoShot = two.cpu.getSnapshot();

    const BHTEntry& twoEntry = twoShot.bht[5];

    check(twoEntry.valid && twoEntry.tag == 20u,
        "T13 二位预测 BHT 表项已训练");

    check(twoEntry.counter == 2u,
        "T13 二位预测计数器停在弱跳转状态");

    const BTBEntry& btbEntry = twoShot.btb[5];

    check(btbEntry.valid && btbEntry.tag == 20u,
        "T13 BTB 记录分支目标");

    check(btbEntry.target != 20u,
        "T13 BTB 目标地址不为分支自身");
}

void testFourModes()
{
    std::cout << "\n--- T14 四种运行模式对比 ---\n";

    const RunMode modes[4] = {
        RunMode::Baseline,
        RunMode::Forwarding,
        RunMode::OneBitPredict,
        RunMode::TwoBitPredict
    };

    std::array<RunResult, 4> runs;

    for (int index = 0; index < 4; ++index) {
        runs[index] = runCase("T12_LOOP_SUM", modes[index]);
    }

    bool allFinished = true;

    for (int index = 0; index < 4; ++index) {
        if (!runs[index].assembled || !runs[index].finished) {
            allFinished = false;
        }
    }

    check(allFinished, "T14 四种模式均正常结束");

    bool sameRegisters = true;

    for (int index = 1; index < 4; ++index) {
        for (std::size_t reg = 0; reg < REGISTER_COUNT; ++reg) {
            if (runs[index].registers[reg] !=
                runs[0].registers[reg]) {
                sameRegisters = false;
            }
        }
    }

    check(sameRegisters, "T14 四种模式最终寄存器一致");

    bool sameMemory = true;

    for (int index = 1; index < 4; ++index) {
        if (runs[index].cpu.readMemoryWord(0) !=
            runs[0].cpu.readMemoryWord(0)) {
            sameMemory = false;
        }
    }

    check(sameMemory, "T14 四种模式最终内存一致");

    check(runs[1].stats.cycles <= runs[0].stats.cycles,
        "T14 前递模式周期数不多于基准模式");

    check(runs[3].stats.cycles <= runs[1].stats.cycles,
        "T14 二位预测周期数不多于前递模式");

    check(runs[0].stats.cycles > runs[3].stats.cycles,
        "T14 优化模式相对基准有明显加速");

    check(nearlyEqual(
        runs[0].stats.cpi(),
        static_cast<double>(runs[0].stats.cycles) /
        static_cast<double>(runs[0].stats.retiredInstructions)),
        "T14 CPI 计算一致");

    check(nearlyEqual(
        runs[0].stats.ipc(),
        static_cast<double>(runs[0].stats.retiredInstructions) /
        static_cast<double>(runs[0].stats.cycles)),
        "T14 IPC 计算一致");
}

void testFaults()
{
    std::cout << "\n--- T15 非法指令及地址 ---\n";

    RunResult invalid = runMachineCode(
        { 0xFFFFFFFFu },
        RunMode::Forwarding);

    check(invalid.faulted,
        "T15 非法指令触发错误");

    check(!invalid.error.empty(),
        "T15 非法指令给出错误信息");

    check(invalid.error.find("Invalid instruction") !=
              std::string::npos,
        "T15 非法指令错误信息内容");

    check(invalid.finished,
        "T15 异常后停止执行");

    // 异常发生后不允许再继续写寄存器
    checkU32("T15 异常后寄存器未被污染",
        invalid.registers[1], 0u);

    RunResult misaligned = runAssembly(
        "addi x1, x0, 2\nlw x2, 0(x1)\n",
        RunMode::Forwarding);

    check(misaligned.faulted,
        "T15 非对齐访存触发错误");

    check(!misaligned.error.empty(),
        "T15 非对齐访存给出错误信息");

    check(misaligned.error.find("Misaligned") !=
              std::string::npos,
        "T15 非对齐访存错误信息内容");

    checkU32("T15 非对齐 Load 不写回",
        misaligned.registers[2], 0u);
}

void testDrain()
{
    std::cout << "\n--- T16 流水线排空 ---\n";

    RunResult r = runCase("T16_DRAIN", RunMode::Forwarding);

    check(r.assembled && r.finished,
        "T16 程序汇编并运行结束");

    checkU64("T16 6条指令执行10周期", r.stats.cycles, 10u);
    checkU64("T16 完成指令数 6",
        r.stats.retiredInstructions, 6u);
    checkU32("T16 最后一条指令写回结果",
        r.registers[6], 6u);

    check(r.cpu.getHistory().size() == r.stats.cycles,
        "T16 周期记录数量与周期数一致");
}

void testFalseHazard()
{
    std::cout << "\n--- E01 不使用 rs2 的指令 ---\n";

    RunResult r = runCase("E01_RS2_FALSE_HAZARD",
        RunMode::Baseline);

    check(r.assembled && r.finished,
        "E01 程序汇编并运行结束");

    checkU64("E01 不产生伪数据冒险",
        r.stats.stallCycles, 0u);

    checkU32("E01 x3 立即数正确",
        r.registers[3], 2047u);
}

void testX0NoForward()
{
    std::cout << "\n--- E02 x0 不作为前递来源 ---\n";

    RunResult r = runCase("E02_X0_NOT_SOURCE",
        RunMode::Forwarding);

    check(r.assembled && r.finished,
        "E02 程序汇编并运行结束");

    checkU32("E02 x2", r.registers[2], 0u);
    checkU64("E02 无前递动作", r.stats.forwardingCount, 0u);
}

Instruction makeInstruction(
    uint8_t rs1,
    uint8_t rs2,
    uint8_t rd,
    bool usesRs1,
    bool usesRs2)
{
    Instruction instruction;

    instruction.type = InstructionType::ADD;
    instruction.rs1 = rs1;
    instruction.rs2 = rs2;
    instruction.rd = rd;
    instruction.usesRs1 = usesRs1;
    instruction.usesRs2 = usesRs2;

    return instruction;
}

void testHazardUnitDirect()
{
    std::cout << "\n--- E03 无效指令不触发停顿 ---\n";

    HazardUnit hazard;

    PipelineState state;

    state.pc = 8;

    state.ifId.meta.valid = true;
    state.ifId.meta.pc = 4;
    state.ifId.meta.raw = 0x00100093u;

    // ID/EX 中没有有效指令
    const Instruction decoded =
        makeInstruction(5, 0, 6, true, false);

    HazardSignals idle = hazard.detect(state, decoded, false);

    check(!idle.StallF && !idle.StallD,
        "E03 无效指令不产生停顿");

    check(!idle.FlushD && !idle.FlushE,
        "E03 无效指令不产生冲刷");


    std::cout << "\n--- E04 新Load优先于旧MEM/WB ---\n";

    PipelineState state2;

    // EX/MEM：较新的 Load 指令，尚未取得访存结果
    state2.exMem.meta.valid = true;
    state2.exMem.control.RegWrite = true;
    state2.exMem.control.MemRead = true;
    state2.exMem.instruction = makeInstruction(0, 0, 1, true, false);
    state2.exMem.aluResult = 0xDEADBEEFu;

    // MEM/WB：较旧的同目的寄存器指令
    state2.memWb.meta.valid = true;
    state2.memWb.control.RegWrite = true;
    state2.memWb.instruction = makeInstruction(0, 0, 1, true, false);
    state2.memWb.writeBackData = 0x00001111u;

    state2.idEx.meta.valid = true;
    state2.idEx.instruction = makeInstruction(1, 0, 2, true, false);
    state2.idEx.control.RegWrite = true;

    const Instruction consumer =
        makeInstruction(1, 0, 2, true, false);

    HazardSignals signals = hazard.detect(state2, consumer, true);

    check(signals.Forward1E != ForwardSource::EX_MEM,
        "E04 Load 不通过 EX/MEM 前递 ALU 结果");

    check(signals.Forward1E != ForwardSource::MEM_WB,
        "E04 不回退使用更旧的 MEM/WB 数值");


    std::cout << "\n--- E07 EX 重定向优先于停顿 ---\n";

    PipelineState state3;

    // ID/EX：Load
    state3.idEx.meta.valid = true;
    state3.idEx.control.RegWrite = true;
    state3.idEx.control.MemRead = true;
    state3.idEx.instruction = makeInstruction(0, 0, 5, true, false);

    // IF/ID：依赖该 Load 的指令
    state3.ifId.meta.valid = true;

    const Instruction dependent =
        makeInstruction(5, 0, 6, true, false);

    HazardSignals loadUse = hazard.detect(state3, dependent, true);

    check(loadUse.StallF && loadUse.StallD && loadUse.FlushE,
        "E07 Load-use 正常触发停顿");

    RedirectInfo redirect;
    redirect.valid = true;
    redirect.targetPC = 0x40;
    redirect.fromEX = true;

    hazard.applyRedirect(loadUse, redirect);

    check(!loadUse.StallF && !loadUse.StallD,
        "E07 EX 重定向取消年轻指令停顿");

    check(loadUse.FlushD && loadUse.FlushE,
        "E07 EX 重定向同时冲刷 IF 与 ID");

    check(loadUse.controlHazard,
        "E07 标记控制冒险");
}

void testNestedLoop()
{
    std::cout << "\n--- E09 嵌套循环与预测器差异 ---\n";

    RunResult two = runCase("E09_NESTED_LOOP",
        RunMode::TwoBitPredict);
    RunResult one = runCase("E09_NESTED_LOOP",
        RunMode::OneBitPredict);

    check(two.assembled && two.finished,
        "E09 程序汇编并运行结束");

    checkU32("E09 累加结果", two.registers[3], 110u);

    check(one.stats.correctPredictions <
          two.stats.correctPredictions,
        "E09 二位预测优于一位预测");

    check(two.stats.cycles < one.stats.cycles,
        "E09 二位预测周期数更少");
}

void testPredictorDirect()
{
    std::cout << "\n--- E05 BHT 索引冲突检查 Tag ---\n";

    BranchPredictor predictor;

    predictor.setMode(PredictorMode::OneBit);

    const uint32_t branchWord = 0x00000063u;

    predictor.update(0, true, 0x10);

    const PredictionResult trained =
        predictor.predict(0, branchWord);

    const PredictionResult conflict =
        predictor.predict(256, branchWord);

    check(trained.taken && trained.predictionMade,
        "E05 同一条分支命中已训练表项");

    check(!conflict.taken,
        "E05 索引冲突时使用初始状态");

    std::cout << "\n--- E06 计数器饱和 ---\n";

    BranchPredictor counter;

    counter.setMode(PredictorMode::TwoBit);

    for (int i = 0; i < 8; ++i) {
        counter.update(4, true, 0x20);
    }

    check(counter.getBHT()[1].counter == 3u,
        "E06 计数器上界为 3");

    for (int i = 0; i < 8; ++i) {
        counter.update(4, false, 0x20);
    }

    check(counter.getBHT()[1].counter == 0u,
        "E06 计数器下界为 0");
}

void testJalLinkForward()
{
    std::cout << "\n--- E08 JAL 的 PC+4 前递 ---\n";

    RunResult r = runCase("E08_JAL_LINK_FORWARD",
        RunMode::Forwarding);

    check(r.assembled && r.finished,
        "E08 程序汇编并运行结束");

    checkU32("E08 x1 链接地址", r.registers[1], 4u);
    checkU32("E08 x2 使用前递的链接值",
        r.registers[2], 4u);
}

// ============================================================
// 5. 性能对比表
// ============================================================

void printBenchmarkRow(const std::string& name, RunMode mode)
{
    RunResult r = runCase(name, mode);

    const char* modeNames[4] = {
        "Baseline", "Forwarding", "OneBit", "TwoBit"
    };

    std::cout << "| " << modeNames[static_cast<int>(mode)]
              << " | " << r.stats.cycles
              << " | " << r.stats.retiredInstructions
              << " | " << r.stats.cpi()
              << " | " << r.stats.ipc()
              << " | " << r.stats.stallCycles
              << " | " << r.stats.forwardingCount
              << " | " << r.stats.flushCount
              << " | " << r.stats.predictionAccuracy()
              << " |\n";
}

void printBenchmark(const std::string& name)
{
    std::cout << "\n#### " << name << "\n\n";

    std::cout << "| 模式 | cycles | retired | CPI | IPC | "
                 "stall | fwd | flush | 预测准确率(%) |\n";
    std::cout << "|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";

    printBenchmarkRow(name, RunMode::Baseline);
    printBenchmarkRow(name, RunMode::Forwarding);
    printBenchmarkRow(name, RunMode::OneBitPredict);
    printBenchmarkRow(name, RunMode::TwoBitPredict);

    const RunResult base = runCase(name, RunMode::Baseline);

    std::cout << "\n| 模式 | speedup |\n|---|---:|\n";

    const RunMode modes[4] = {
        RunMode::Baseline,
        RunMode::Forwarding,
        RunMode::OneBitPredict,
        RunMode::TwoBitPredict
    };

    const char* modeNames[4] = {
        "Baseline", "Forwarding", "OneBit", "TwoBit"
    };

    for (int index = 0; index < 4; ++index) {

        const RunResult r = runCase(name, modes[index]);

        const double speedup =
            static_cast<double>(base.stats.cycles) /
            static_cast<double>(r.stats.cycles);

        std::cout << "| " << modeNames[index]
                  << " | " << speedup << " |\n";
    }
}

void printDemo(const std::string& name)
{
    const auto it = gDemos.find(name);

    if (it == gDemos.end()) {
        return;
    }

    std::cout << "\n### " << name << "\n\n";

    std::cout << "| 模式 | cycles | stall | fwd | flush | "
                 "x1 | x2 | x3 | x4 | Memory[0] |\n";
    std::cout << "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|\n";

    const char* modeNames[4] = {
        "Baseline", "Forwarding", "OneBit", "TwoBit"
    };

    const RunMode modes[4] = {
        RunMode::Baseline,
        RunMode::Forwarding,
        RunMode::OneBitPredict,
        RunMode::TwoBitPredict
    };

    for (int index = 0; index < 4; ++index) {

        const Setup setup = (name == "D2_LOAD_USE")
            ? Setup([](CPU& cpu) { cpu.writeMemoryWord(0, 15); })
            : Setup();

        RunResult r = runAssembly(
            it->second.source,
            modes[index],
            setup
        );

        std::cout << "| " << modeNames[index]
                  << " | " << r.stats.cycles
                  << " | " << r.stats.stallCycles
                  << " | " << r.stats.forwardingCount
                  << " | " << r.stats.flushCount
                  << " | " << r.registers[1]
                  << " | " << r.registers[2]
                  << " | " << r.registers[3]
                  << " | " << r.registers[4]
                  << " | " << r.cpu.readMemoryWord(0)
                  << " |\n";
    }
}

void printFinalState(const std::string& name)
{
    RunResult r = runCase(name, RunMode::TwoBitPredict);

    std::cout << "\n" << name << " :";

    for (uint8_t index = 1; index <= 6; ++index) {
        std::cout << " x" << static_cast<int>(index)
                  << "=" << r.registers[index];
    }

    std::cout << " Memory[0]=" << r.cpu.readMemoryWord(0) << "\n";
}

// ============================================================
// 6. 主函数
// ============================================================

std::string locateProgramFile()
{
    const char* candidates[] = {
        "tests/test_programs.asm",
        "../tests/test_programs.asm",
        "test_programs.asm"
    };

    for (const char* item : candidates) {

        std::ifstream stream(item);

        if (stream) {
            return item;
        }
    }

    return "";
}

} // anonymous namespace


int main(int argc, char* argv[])
{
    bool benchmarkMode = false;
    bool demoMode = false;

    for (int index = 1; index < argc; ++index) {

        const std::string option = argv[index];

        if (option == "--bench") {
            benchmarkMode = true;
        }

        if (option == "--demo") {
            demoMode = true;
        }
    }

    const std::string path = locateProgramFile();

    if (path.empty()) {
        std::cout << "Cannot find tests/test_programs.asm\n";
        std::cout << "Run this program from the project root "
                     "directory.\n";
        return 2;
    }

    const std::vector<TestCase> cases = loadCases(path, "TEST");

    for (const TestCase& item : cases) {
        gCases[item.name] = item;
    }

    const std::vector<TestCase> demos = loadCases(path, "DEMO");

    for (const TestCase& item : demos) {
        gDemos[item.name] = item;
    }

    if (demoMode) {

        std::cout << "RISC-V Pipeline PPT Demo Programs\n";

        const char* names[5] = {
            "D1_RAW", "D2_LOAD_USE", "D3_PRIORITY",
            "D4_CONTROL", "D5_PREDICTION"
        };

        for (const char* item : names) {
            printDemo(item);
        }

        return 0;
    }

    if (gCases.empty()) {
        std::cout << "No test case found in " << path << "\n";
        return 2;
    }

    if (benchmarkMode) {

        std::cout << "RISC-V Pipeline Benchmark\n";

        printBenchmark("T12_LOOP_SUM");
        printBenchmark("T06_RAW_FORWARDING");
        printBenchmark("T10_BRANCH_FLUSH");
        printBenchmark("E09_NESTED_LOOP");

        std::cout << "\nFinal state\n";
        printFinalState("T12_LOOP_SUM");

        return 0;
    }

    std::cout << "RISC-V Pipeline Automated Test\n";
    std::cout << "Test file: " << path << "\n";
    std::cout << "Case count: " << gCases.size() << "\n";

    testAcceptance();
    testArithmetic();
    testImmediate();
    testMemory();
    testZeroRegister();
    testNoHazard();
    testRawForwarding();
    testForwardPriority();
    testLoadUse();
    testStoreForwarding();
    testBranchFlush();
    testJump();

    uint64_t baselineCycles = 0;
    uint64_t forwardingCycles = 0;
    uint64_t oneBitCycles = 0;
    uint64_t twoBitCycles = 0;

    testLoopSum(
        baselineCycles,
        forwardingCycles,
        oneBitCycles,
        twoBitCycles
    );

    testPredictor();
    testFourModes();
    testFaults();
    testDrain();

    testFalseHazard();
    testX0NoForward();
    testHazardUnitDirect();
    testPredictorDirect();
    testJalLinkForward();
    testNestedLoop();

    std::cout << "\n============================================\n";
    std::cout << "T12 四种模式周期数: Baseline="
              << baselineCycles
              << "  Forwarding=" << forwardingCycles
              << "  OneBit=" << oneBitCycles
              << "  TwoBit=" << twoBitCycles << "\n";

    std::cout << "============================================\n";
    std::cout << "Passed: " << passCount
              << "   Failed: " << failCount << "\n";

    if (failCount == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }

    std::cout << "Some tests failed.\n";
    return 1;
}