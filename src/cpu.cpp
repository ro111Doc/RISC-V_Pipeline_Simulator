#include "cpu.h"

#include <exception>
#include <stdexcept>

namespace rv32 {

// ==================================================
// 1. CPU构造函数
// ==================================================

CPU::CPU()
{
    config = makeConfig(RunMode::Forwarding);

    reset();
}


// ==================================================
// 2. 程序装载
// ==================================================

void CPU::loadProgram(
    const std::vector<uint32_t>& machineCode)
{
    instructionMemory.load(machineCode);

    reset();
}


// ==================================================
// 3. CPU复位
// ==================================================

void CPU::reset()
{
    // 清空寄存器和数据存储器
    registers.reset();
    dataMemory.reset();

    // 重置流水线
    pipeline.reset();

    // 重置分支预测器
    predictor.reset();
    predictor.setMode(config.predictorMode);

    // 重置性能统计模块
    statistics.reset();

    // 清空周期记录
    lastCycle = CycleRecord{};

    // 清空异常状态
    faulted = false;
    errorMessage.clear();

    // 空程序直接视为执行结束
    finished = programCompleted();
}


// ==================================================
// 4. 判断程序是否执行结束
// ==================================================

bool CPU::programCompleted() const
{
    return pipeline.getState().pc ==
               instructionMemory.endAddress()
           &&
           pipeline.isEmpty();
}


// ==================================================
// 5. 设置异常状态
// ==================================================

void CPU::setFault(
    const std::string& message)
{
    faulted = true;

    finished = true;

    errorMessage = message;
}


// ==================================================
// 6. 单周期执行
// ==================================================

bool CPU::step()
{
    // 已结束或发生异常时停止执行
    if (finished || faulted) {
        return false;
    }

    // 检查最大执行周期数
    if (statistics.getStats().cycles >=
        config.maxCycles) {

        setFault(
            "Maximum cycle limit exceeded"
        );

        return false;
    }

    try {

        // 推进一个流水线周期
        lastCycle = pipeline.step(
            registers,
            instructionMemory,
            dataMemory,
            hazardUnit,
            predictor,
            config
        );

        // 保存周期记录并更新性能统计
        statistics.recordCycle(lastCycle);

        // 检查程序是否正常执行结束
        if (programCompleted()) {
            finished = true;
        }

        return true;
    }

    catch (const std::exception& error) {

        setFault(error.what());

        return false;
    }
}


// ==================================================
// 7. 连续执行
// ==================================================

void CPU::run()
{
    while (!finished && !faulted) {

        if (!step()) {
            break;
        }
    }
}


// ==================================================
// 8. 获取运行状态
// ==================================================

bool CPU::isFinished() const
{
    return finished;
}


bool CPU::isFaulted() const
{
    return faulted;
}


// ==================================================
// 9. 设置CPU运行配置
// ==================================================

void CPU::setConfig(
    const CPUConfig& newConfig)
{
    // 不允许在执行过程中切换运行模式
    if (statistics.getStats().cycles != 0) {

        throw std::logic_error(
            "Reset CPU before changing configuration"
        );
    }

    if (newConfig.maxCycles == 0) {

        throw std::invalid_argument(
            "Maximum cycle count must be positive"
        );
    }

    config = newConfig;

    predictor.reset();

    predictor.setMode(config.predictorMode);
}


CPUConfig CPU::getConfig() const
{
    return config;
}


// ==================================================
// 10. 获取当前PC
// ==================================================

uint32_t CPU::getPC() const
{
    return pipeline.getState().pc;
}


// ==================================================
// 11. 寄存器访问
// ==================================================

uint32_t CPU::getRegister(
    uint8_t index) const
{
    return registers.read(index);
}


void CPU::setRegister(
    uint8_t index,
    uint32_t value)
{
    // 只允许在程序执行前设置初始值
    if (statistics.getStats().cycles != 0) {

        throw std::logic_error(
            "Cannot modify registers during execution"
        );
    }

    registers.write(index, value);
}


// ==================================================
// 12. 数据存储器访问
// ==================================================

uint32_t CPU::readMemoryWord(
    uint32_t address) const
{
    return dataMemory.readWord(address);
}


uint8_t CPU::readMemoryByte(
    uint32_t address) const
{
    return dataMemory.readByte(address);
}


void CPU::writeMemoryWord(
    uint32_t address,
    uint32_t value)
{
    // 只允许在程序执行前设置初始数据
    if (statistics.getStats().cycles != 0) {

        throw std::logic_error(
            "Cannot modify memory during execution"
        );
    }

    dataMemory.writeWord(address, value);
}


// ==================================================
// 13. 获取CPU完整状态快照
// ==================================================

CPUSnapshot CPU::getSnapshot() const
{
    CPUSnapshot snapshot{};

    snapshot.cycle =
        statistics.getStats().cycles;

    snapshot.pc =
        pipeline.getState().pc;

    snapshot.pipeline =
        pipeline.getState();

    snapshot.registers =
        registers.getAll();

    snapshot.lastCycle =
        lastCycle;

    snapshot.stats =
        statistics.getStats();

    snapshot.config =
        config;

    snapshot.bht =
        predictor.getBHT();

    snapshot.btb =
        predictor.getBTB();

    snapshot.finished =
        finished;

    snapshot.faulted =
        faulted;

    snapshot.errorMessage =
        errorMessage;

    return snapshot;
}


// ==================================================
// 14. 获取性能统计结果
// ==================================================

const PerformanceStats&
CPU::getStats() const
{
    return statistics.getStats();
}


// ==================================================
// 15. 获取历史周期记录
// ==================================================

const std::vector<CycleRecord>&
CPU::getHistory() const
{
    return statistics.getHistory();
}

} // namespace rv32
