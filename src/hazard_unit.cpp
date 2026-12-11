
#include "hazard_unit.h"

namespace rv32 {

// ============================================================
// 1. 选择前递来源
// 优先级：EX/MEM > MEM/WB > Register
// ============================================================

ForwardSource HazardUnit::selectForwardSource(
    uint8_t sourceReg,
    const PipelineState& state
) const
{
    if (sourceReg == ZERO_REGISTER) {
        return ForwardSource::Register;
    }

    // 优先检查 EX/MEM 中较新的生产者
    if (state.exMem.meta.valid &&
        state.exMem.control.RegWrite &&
        state.exMem.instruction.rd == sourceReg) {

        // EX/MEM 中的 Load 尚不能提供最终加载数据。
        // 不能错误地退回使用更旧的 MEM/WB 数据。
        if (state.exMem.control.MemRead) {
            return ForwardSource::Register;
        }

        return ForwardSource::EX_MEM;
    }

    // 再检查 MEM/WB
    if (state.memWb.meta.valid &&
        state.memWb.control.RegWrite &&
        state.memWb.instruction.rd == sourceReg) {

        return ForwardSource::MEM_WB;
    }

    return ForwardSource::Register;
}


// ============================================================
// 2. Load-use 冒险检测
// ID/EX 中的 Load 与 IF/ID 中的指令存在 RAW 依赖
// ============================================================

bool HazardUnit::detectLoadUse(
    const PipelineState& state,
    const Instruction& decodedD
) const
{
    if (!state.ifId.meta.valid || !state.idEx.meta.valid) {
        return false;
    }

    const Instruction& producer = state.idEx.instruction;

    if (!state.idEx.control.MemRead ||
        !state.idEx.control.RegWrite) {
        return false;
    }

    const uint8_t destination = producer.rd;

    if (destination == ZERO_REGISTER) {
        return false;
    }

    const bool dependOnRs1 =
        decodedD.usesRs1 &&
        decodedD.rs1 == destination;

    const bool dependOnRs2 =
        decodedD.usesRs2 &&
        decodedD.rs2 == destination;

    return dependOnRs1 || dependOnRs2;
}


// ============================================================
// 3. 关闭前递时的数据相关检测
// 检查 ID/EX、EX/MEM 中尚未写回的指令
// MEM/WB 在本周期写回后，ID 可以读取新值
// ============================================================

bool HazardUnit::detectWithoutForwarding(
    const PipelineState& state,
    const Instruction& decodedD
) const
{
    if (!state.ifId.meta.valid) {
        return false;
    }

    auto dependsOn = [&decodedD](const Instruction& producer) {
        if (producer.rd == ZERO_REGISTER) {
            return false;
        }

        const bool rs1Dependency =
            decodedD.usesRs1 &&
            decodedD.rs1 == producer.rd;

        const bool rs2Dependency =
            decodedD.usesRs2 &&
            decodedD.rs2 == producer.rd;

        return rs1Dependency || rs2Dependency;
    };

    // ID/EX 中的指令尚未完成执行
    if (state.idEx.meta.valid &&
        state.idEx.control.RegWrite &&
        dependsOn(state.idEx.instruction)) {
        return true;
    }

    // EX/MEM 中的指令尚未完成写回
    if (state.exMem.meta.valid &&
        state.exMem.control.RegWrite &&
        dependsOn(state.exMem.instruction)) {
        return true;
    }

    return false;
}


// ============================================================
// 4. 综合检测数据冒险
// ============================================================

HazardSignals HazardUnit::detect(
    const PipelineState& state,
    const Instruction& decodedD,
    bool enableForwarding
) const
{
    HazardSignals signals;

    signals.Forward1E = ForwardSource::Register;
    signals.Forward2E = ForwardSource::Register;


    // Load-use 无论是否开启前递，都需要检测
    signals.loadUseHazard =
        detectLoadUse(state, decodedD);

    if (enableForwarding) {

        // 开启前递：为 EX 阶段两个源操作数选择来源
        if (state.idEx.meta.valid) {

            const Instruction& instruction =
                state.idEx.instruction;

            if (instruction.usesRs1) {
                signals.Forward1E =
                    selectForwardSource(instruction.rs1, state);
            }

            if (instruction.usesRs2) {
                signals.Forward2E =
                    selectForwardSource(instruction.rs2, state);
            }
        }

        signals.dataHazard =
            signals.loadUseHazard ||
            signals.Forward1E != ForwardSource::Register ||
            signals.Forward2E != ForwardSource::Register;

        // Load-use：冻结 IF、ID，并向 EX 注入气泡
        if (signals.loadUseHazard) {
            signals.StallF = true;
            signals.StallD = true;
            signals.FlushE = true;
        }
    }
    else {

        // 关闭前递：等待相关生产者完成写回
        signals.dataHazard =
            detectWithoutForwarding(state, decodedD);

        if (signals.dataHazard) {
            signals.StallF = true;
            signals.StallD = true;
            signals.FlushE = true;
        }
    }

    return signals;
}


// ============================================================
// 5. 控制流重定向处理
//
// 优先级：
// EX 重定向 > 数据停顿 > ID 阶段 JAL 重定向
// ============================================================

void HazardUnit::applyRedirect(
    HazardSignals& signals,
    const RedirectInfo& redirect
) const
{
    if (!redirect.valid) {
        return;
    }

    signals.controlHazard = true;

    // EX 阶段重定向优先级最高
    if (redirect.fromEX) {

        // 清除年轻指令造成的停顿
        signals.StallF = false;
        signals.StallD = false;

        // 冲刷错误路径上的年轻指令
        signals.FlushD = true;
        signals.FlushE = true;

        return;
    }

    // ID 阶段 JAL 不得越过数据停顿
    if (signals.StallF || signals.StallD) {
        return;
    }

    // ID 阶段 JAL 重定向
    signals.FlushD = true;
}

} // namespace rv32

