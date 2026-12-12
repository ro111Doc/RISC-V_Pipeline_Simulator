
#include "pipeline.h"
#include "registers.h"
#include "memory.h"
#include "alu.h"
#include "hazard_unit.h"
#include "branch_predictor.h"
#include "statistics.h"

#include <cstddef>
#include <stdexcept>

namespace rv32 {

namespace {

// ==================================================
// 1. IF：取指阶段
// ==================================================

IF_ID fetchStage(
    uint32_t pc,
    uint64_t instructionId,
    const InstructionMemory& instructionMemory)
{
    IF_ID result{};

    // 程序已经取指结束
    if (pc == instructionMemory.endAddress()) {
        return result;
    }

    // 检查指令地址是否合法
    if (pc % INSTRUCTION_SIZE != 0 ||
        !instructionMemory.contains(pc)) {
        throw std::runtime_error(
            "Invalid instruction address"
        );
    }

    result.meta.valid = true;
    result.meta.instructionId = instructionId;

    result.meta.pc = pc;
    result.meta.pcPlus4 = pc + INSTRUCTION_SIZE;

    // 从指令存储器读取32位机器码
    result.meta.raw = instructionMemory.read(pc);

    // 基础版本默认顺序执行
    result.meta.predictedNextPC =
        result.meta.pcPlus4;

    result.meta.predictedTaken = false;
    result.meta.predictionMade = false;

    return result;
}


// ==================================================
// 2. ID：译码阶段
// ==================================================

ID_EX decodeStage(
    const IF_ID& input,
    const RegisterFile& registers)
{
    ID_EX result{};

    // 无效指令或流水线气泡
    if (!input.meta.valid) {
        return result;
    }

    result.meta = input.meta;

    // 指令译码
    result.instruction =
        decodeInstruction(input.meta.raw);

    // 检查指令是否合法
    if (result.instruction.type ==
        InstructionType::INVALID) {
        throw std::runtime_error(
            "Invalid instruction in ID stage"
        );
    }

    // 生成控制信号
    result.control =
        generateControlSignals(result.instruction);

    // 读取源寄存器rs1
    if (result.instruction.usesRs1) {
        result.regData1 = registers.read(
            result.instruction.rs1
        );
    }

    // 读取源寄存器rs2
    if (result.instruction.usesRs2) {
        result.regData2 = registers.read(
            result.instruction.rs2
        );
    }

    return result;
}


// ==================================================
// 3. EX：执行阶段
// ==================================================

EX_MEM executeStage(
    const ID_EX& input,
    uint32_t source1,
    uint32_t source2)
{
    EX_MEM result{};

    if (!input.meta.valid) {
        return result;
    }

    result.meta = input.meta;
    result.instruction = input.instruction;
    result.control = input.control;

    // ----------------------------------------------
    // 选择ALU的第一个操作数
    // ----------------------------------------------

    uint32_t operand1 =
        input.control.AluSrc1 == ALUSrc1::PC
        ? input.meta.pc
        : source1;

    // ----------------------------------------------
    // 选择ALU的第二个操作数
    // ----------------------------------------------

    uint32_t operand2 =
        input.control.AluSrc2 == ALUSrc2::Immediate
        ? static_cast<uint32_t>(
            input.instruction.imm)
        : source2;

    // 执行ALU运算
    result.aluResult = ALU::execute(
        input.control.AluContrl,
        operand1,
        operand2
    );

    // Store指令需要保存rs2的数据
    result.storeData = source2;

    // ----------------------------------------------
    // 条件分支指令
    // ----------------------------------------------

    if (input.control.Branch != BranchType::None) {

        result.branchTaken = ALU::evaluateBranch(
            input.control.Branch,
            source1,
            source2
        );

        result.branchTarget = result.aluResult;
    }

    // ----------------------------------------------
    // JAL直接跳转
    // ----------------------------------------------

    else if (input.control.Jal) {

        result.branchTaken = true;

        result.branchTarget =
            input.meta.pc +
            static_cast<uint32_t>(
                input.instruction.imm
            );
    }

    // ----------------------------------------------
    // JALR间接跳转
    // ----------------------------------------------

    else if (input.control.Jalr) {

        result.branchTaken = true;

        // RISC-V规定目标地址最低位清零
        result.branchTarget =
            result.aluResult & ~1u;
    }

    return result;
}


// ==================================================
// 4. MEM：访存阶段
// ==================================================

MEM_WB memoryStage(
    const EX_MEM& input,
    DataMemory& dataMemory)
{
    MEM_WB result{};

    if (!input.meta.valid) {
        return result;
    }

    result.meta = input.meta;
    result.instruction = input.instruction;
    result.control = input.control;
    result.aluResult = input.aluResult;

    uint32_t address = input.aluResult;

    // ----------------------------------------------
    // Load指令：读取数据存储器
    // ----------------------------------------------

    if (input.control.MemRead) {

        switch (input.control.MemSize) {

            case MemoryAccess::Byte: {

                uint32_t value =
                    dataMemory.readByte(address);

                // LB需要符号扩展
                // LBU不需要符号扩展
                if (!input.control.LoadUnsigned &&
                    (value & 0x80u)) {
                    value |= 0xFFFFFF00u;
                }

                result.memoryData = value;
                break;
            }

            case MemoryAccess::Half: {

                uint32_t value =
                    dataMemory.readHalf(address);

                // LH需要符号扩展
                // LHU不需要符号扩展
                if (!input.control.LoadUnsigned &&
                    (value & 0x8000u)) {
                    value |= 0xFFFF0000u;
                }

                result.memoryData = value;
                break;
            }

            case MemoryAccess::Word:

                result.memoryData =
                    dataMemory.readWord(address);
                break;

            default:

                throw std::runtime_error(
                    "Invalid load size"
                );
        }
    }


    // ----------------------------------------------
    // Store指令：写入数据存储器
    // ----------------------------------------------

    if (input.control.MemWrite != 0) {

        switch (input.control.MemSize) {

            case MemoryAccess::Byte:

                dataMemory.writeByte(
                    address,
                    static_cast<uint8_t>(
                        input.storeData
                    )
                );
                break;

            case MemoryAccess::Half:

                dataMemory.writeHalf(
                    address,
                    static_cast<uint16_t>(
                        input.storeData
                    )
                );
                break;

            case MemoryAccess::Word:

                dataMemory.writeWord(
                    address,
                    input.storeData
                );
                break;

            default:

                throw std::runtime_error(
                    "Invalid store size"
                );
        }
    }


    // ----------------------------------------------
    // 选择最终写回寄存器的数据
    // ----------------------------------------------

    if (input.control.LoadNpc) {

        // JAL / JALR：写回PC+4
        result.writeBackData =
            input.meta.pcPlus4;
    }

    else if (input.control.MemToReg) {

        // Load：写回存储器读取结果
        result.writeBackData =
            result.memoryData;
    }

    else {

        // 普通算术逻辑指令：写回ALU结果
        result.writeBackData =
            result.aluResult;
    }

    return result;
}


// ==================================================
// 5. WB：写回阶段
// ==================================================

void writeBackStage(
    const MEM_WB& input,
    RegisterFile& registers)
{
    if (!input.meta.valid) {
        return;
    }

    // 根据RegWrite判断是否写回寄存器
    if (input.control.RegWrite) {

        registers.write(
            input.instruction.rd,
            input.writeBackData
        );
    }
}

} // anonymous namespace


// ==================================================
// 6. Pipeline状态管理
// ==================================================

void Pipeline::reset()
{
    // 清空当前周期和下一周期状态
    current = PipelineState{};
    next = PipelineState{};

    // 重置周期编号
    cycle = 0;
    exBubble = false;

    // 重置动态指令编号
    nextInstructionId = 1;
}


const PipelineState& Pipeline::getState() const
{
    return current;
}


bool Pipeline::isEmpty() const
{
    // 判断四组流水线寄存器是否全部为空
    return !current.ifId.meta.valid &&
           !current.idEx.meta.valid &&
           !current.exMem.meta.valid &&
           !current.memWb.meta.valid;
}


// ==================================================
// 7. Pipeline核心周期调度函数
// 每调用一次，推进一个完整时钟周期
// ==================================================


CycleRecord Pipeline::step(
    RegisterFile& registers,
    const InstructionMemory& instructionMemory,
    DataMemory& dataMemory,
    const HazardUnit& hazardUnit,
    BranchPredictor& predictor,
    const CPUConfig& config)
{
    CycleRecord record{};
    record.cycle = ++cycle;

    next = PipelineState{};
    next.pc = current.pc;

    // ==========================================
    // 1. 事件记录辅助函数
    // ==========================================

    auto addEvent = [&](
        EventType type,
        const InstructionMeta& meta,
        const std::string& message,
        uint8_t reg = 255)
    {
        PipelineEvent event{};

        event.cycle = cycle;
        event.type = type;
        event.instructionId = meta.instructionId;
        event.registerIndex = reg;
        event.message = message;

        record.events.push_back(event);
    };

    auto describe = [](const InstructionMeta& meta) {
        return "I" + std::to_string(meta.instructionId) + " (" +
            disassembleInstruction(decodeInstruction(meta.raw)) + ")";
    };

    // ==========================================
    // 2. WB：写回阶段
    // ==========================================

    writeBackStage(current.memWb, registers);

    if (current.memWb.meta.valid) {

        record.retired = true;

        record.retiredType =
            current.memWb.instruction.type;
    }

    // ==========================================
    // 3. MEM：访存阶段
    // ==========================================

    next.memWb = memoryStage(
        current.exMem,
        dataMemory
    );

    // ==========================================
    // 4. ID预译码与冒险检测
    // ==========================================

    Instruction decodedD{};

    if (current.ifId.meta.valid) {

        decodedD = decodeInstruction(
            current.ifId.meta.raw
        );
    }

    HazardSignals signals = hazardUnit.detect(
        current,
        decodedD,
        config.enableForwarding
    );

    // ==========================================
    // 5. EX阶段数据前递
    // ==========================================

    auto forwardValue = [&](
        ForwardSource source,
        uint32_t original,
        uint8_t reg,
        bool used) -> uint32_t
    {
        if (!current.idEx.meta.valid ||
            !config.enableForwarding ||
            !used ||
            reg == 0 ||
            source == ForwardSource::Register) {

            return original;
        }

        uint32_t value = original;

        if (source == ForwardSource::EX_MEM) {

            if (!current.exMem.meta.valid ||
                !current.exMem.control.RegWrite ||
                current.exMem.instruction.rd != reg ||
                current.exMem.control.MemRead) {

                throw std::logic_error(
                    "Invalid EX/MEM forwarding source"
                );
            }

            if (current.exMem.control.LoadNpc) {

                value =
                    current.exMem.meta.pcPlus4;
            }
            else {

                value =
                    current.exMem.aluResult;
            }
        }

        else if (source == ForwardSource::MEM_WB) {

            if (!current.memWb.meta.valid ||
                !current.memWb.control.RegWrite ||
                current.memWb.instruction.rd != reg) {

                throw std::logic_error(
                    "Invalid MEM/WB forwarding source"
                );
            }

            value =
                current.memWb.writeBackData;
        }

        ++record.forwardedOperands;

        addEvent(
            EventType::Forwarding,
            current.idEx.meta,
            "RAW 数据冒险：" + describe(current.idEx.meta) +
                " 需要 x" + std::to_string(reg) + "；生产指令 " +
                describe(source == ForwardSource::EX_MEM ? current.exMem.meta : current.memWb.meta) +
                (source == ForwardSource::EX_MEM ? " 尚未写回，EX/MEM" : " 在本周期写回，MEM/WB") +
                " -> EX 前递，数据=" + std::to_string(value),
            reg
        );

        return value;
    };

    const Instruction& instE =
        current.idEx.instruction;

    uint32_t source1 = forwardValue(
        signals.Forward1E,
        current.idEx.regData1,
        instE.rs1,
        instE.usesRs1
    );

    uint32_t source2 = forwardValue(
        signals.Forward2E,
        current.idEx.regData2,
        instE.rs2,
        instE.usesRs2
    );

    // ==========================================
    // 6. EX：执行阶段
    // ==========================================

    next.exMem = executeStage(
        current.idEx,
        source1,
        source2
    );

    // ==========================================
    // 7. EX阶段分支与跳转判断
    // ==========================================

    RedirectInfo redirect{};

    if (next.exMem.meta.valid) {

        const EX_MEM& result = next.exMem;

        // 条件分支
        if (result.control.Branch !=
            BranchType::None) {

            uint32_t actualNextPC =
                result.branchTaken
                    ? result.branchTarget
                    : result.meta.pcPlus4;

            record.branchResolved = true;

            record.branchDirectionCorrect =
                result.meta.predictedTaken ==
                result.branchTaken;

            record.branchPredictionCorrect =
                result.meta.predictedNextPC ==
                actualNextPC;

            // 更新BHT与BTB
            predictor.update(
                result.meta.pc,
                result.branchTaken,
                result.branchTarget
            );

            const std::string branchInfo = describe(result.meta) +
                "：预测方向=" + (result.meta.predictedTaken ? "跳转" : "不跳转") +
                "，实际方向=" + (result.branchTaken ? "跳转" : "不跳转") +
                "，预测PC=" + std::to_string(result.meta.predictedNextPC) +
                "，实际PC=" + std::to_string(actualNextPC);
            if (record.branchPredictionCorrect) {

                addEvent(
                    EventType::BranchCorrect,
                    result.meta,
                    branchInfo + "；下一PC预测正确"
                );
            }
            else {

                redirect.valid = true;

                redirect.targetPC = actualNextPC;

                redirect.fromEX = true;

                redirect.mispredicted = true;

                addEvent(
                    EventType::BranchMisprediction,
                    result.meta,
                    branchInfo + "；下一PC预测错误，重定向并冲刷"
                );
            }
        }

        // JALR间接跳转
        else if (result.control.Jalr) {

            redirect.valid = true;

            redirect.targetPC =
                result.branchTarget;

            redirect.fromEX = true;

            redirect.mispredicted = false;

            addEvent(
                EventType::JumpRedirect,
                result.meta,
                describe(result.meta) + "：JALR 间接跳转，目标PC=" + std::to_string(redirect.targetPC)
            );
        }
    }

    // ==========================================
    // 8. ID阶段JAL直接跳转
    // ==========================================

    if (!redirect.valid &&
        !signals.StallD &&
        current.ifId.meta.valid &&
        decodedD.type == InstructionType::JAL) {

        redirect.valid = true;

        redirect.targetPC =
            current.ifId.meta.pc +
            static_cast<uint32_t>(decodedD.imm);

        redirect.fromEX = false;

        redirect.mispredicted = false;

        addEvent(
            EventType::JumpRedirect,
            current.ifId.meta,
            describe(current.ifId.meta) + "：JAL 直接跳转，目标PC=" + std::to_string(redirect.targetPC)
        );
    }

    // ==========================================
    // 9. 控制冒险信号处理
    // ==========================================

    if (redirect.valid) {

        hazardUnit.applyRedirect(
            signals,
            redirect
        );

        // 跳转重定向优先于年轻指令的数据暂停
        signals.StallF = false;
        signals.StallD = false;

        signals.FlushD = true;
        signals.FlushE = redirect.fromEX;

        signals.controlHazard = true;

        signals.dataHazard = record.forwardedOperands != 0;
        signals.loadUseHazard = false;
    }

    record.hazards = signals;

    // ==========================================
    // 10. IF：获取当前周期指令
    // ==========================================

    IF_ID fetched{};

    if (instructionMemory.contains(current.pc)) {

        fetched = fetchStage(
            current.pc,
            nextInstructionId,
            instructionMemory
        );
    }

    else if (
        current.pc != instructionMemory.endAddress()
        &&
        !redirect.valid
        &&
        !signals.StallF
        &&
        isEmpty()
    ) {

        throw std::runtime_error(
            "Invalid instruction address"
        );
    }

    // ==========================================
    // 11. ID：正式译码
    // ==========================================

    if (!signals.FlushE && !signals.StallD) {

        next.idEx = decodeStage(
            current.ifId,
            registers
        );
    }

    // ==========================================
    // 12. NPC选择与流水线状态更新
    // ==========================================

    // 优先级1：跳转重定向
    if (redirect.valid) {

        next.pc = redirect.targetPC;

        next.ifId = IF_ID{};

        if (fetched.meta.valid) {

            ++record.flushedInstructions;

            ++nextInstructionId;
        }

        if (redirect.fromEX) {

            next.idEx = ID_EX{};

            if (current.ifId.meta.valid) {

                ++record.flushedInstructions;
            }
        }

        addEvent(
            EventType::PipelineFlush,
            redirect.fromEX
                ? current.idEx.meta
                : current.ifId.meta,
            "冲刷错误路径指令：" + std::to_string(record.flushedInstructions) + " 条，目标PC=" + std::to_string(redirect.targetPC)
        );
    }

    // 优先级2：数据冒险暂停
    else if (signals.StallF || signals.StallD) {

        next.pc = current.pc;

        next.ifId = current.ifId;

        next.idEx = ID_EX{};

        // 找出阻塞 ID 的真实生产者及冲突寄存器。
        const InstructionMeta* producer = nullptr;
        uint8_t conflict = 255;
        auto check = [&](const auto& stage) {
            if (producer || !stage.meta.valid || !stage.control.RegWrite || stage.instruction.rd == 0) return;
            const auto rd = stage.instruction.rd;
            if ((decodedD.usesRs1 && decodedD.rs1 == rd) || (decodedD.usesRs2 && decodedD.rs2 == rd)) {
                producer = &stage.meta;
                conflict = rd;
            }
        };
        check(current.idEx);
        check(current.exMem);
        const std::string dependency = describe(current.ifId.meta) +
            (producer ? " 依赖 " + describe(*producer) + " 的 x" + std::to_string(conflict) : " 存在数据依赖");
        if (signals.loadUseHazard) {

            addEvent(
                EventType::LoadUseStall,
                current.ifId.meta,
                "Load-Use：" + dependency + "，加载数据尚未就绪；StallF=1, StallD=1, FlushE=1", conflict
            );
        }
        else {

            addEvent(
                EventType::DataStall,
                current.ifId.meta,
                "RAW：" + dependency + "，关闭前递，等待写回；StallF=1, StallD=1, FlushE=1", conflict
            );
        }
    }

    // 优先级3：分支预测或顺序执行
    else if (fetched.meta.valid) {

        PredictionResult prediction =
            predictor.predict(
                fetched.meta.pc,
                fetched.meta.raw
            );

        if (prediction.predictionMade) {

            fetched.meta.predictionMade = true;

            fetched.meta.predictedTaken =
                prediction.taken;

            fetched.meta.predictedNextPC =
                prediction.nextPC;
        }

        next.ifId = fetched;

        next.pc =
            fetched.meta.predictedNextPC;

        ++nextInstructionId;
    }

    // ==========================================
    // 13. 记录各流水线阶段状态
    // ==========================================

    auto recordStage = [&](
        PipelineStage stage,
        const InstructionMeta& meta)
    {
        auto& item = record.stages[
            static_cast<std::size_t>(stage)
        ];

        item.stage = stage;
        item.valid = meta.valid;
        item.instructionId = meta.instructionId;
        item.pc = meta.pc;
        item.raw = meta.raw;

        item.status = meta.valid
            ? StageStatus::Normal
            : StageStatus::Empty;
    };

    recordStage(
        PipelineStage::IF,
        fetched.meta
    );

    recordStage(
        PipelineStage::ID,
        current.ifId.meta
    );

    recordStage(
        PipelineStage::EX,
        current.idEx.meta
    );

    recordStage(
        PipelineStage::MEM,
        current.exMem.meta
    );

    recordStage(
        PipelineStage::WB,
        current.memWb.meta
    );

    auto& ifRecord = record.stages[
        static_cast<std::size_t>(
            PipelineStage::IF
        )
    ];

    auto& idRecord = record.stages[
        static_cast<std::size_t>(
            PipelineStage::ID
        )
    ];

    // 记录被暂停的指令
    if (signals.StallF) {
        ifRecord.valid = false;
        ifRecord.instructionId = 0;

        ifRecord.status =
            StageStatus::Stalled;
    }

    if (signals.StallD && idRecord.valid) {

        idRecord.status =
            StageStatus::Stalled;
    }

    // 记录被冲刷的指令
    if (redirect.valid) {

        if (ifRecord.valid) {

            ifRecord.status =
                StageStatus::Flushed;
        }

        if (redirect.fromEX &&
            idRecord.valid) {

            idRecord.status =
                StageStatus::Flushed;
        }
    }

    // ==========================================
    // 14. 提交下一周期状态
    // ==========================================

    if (exBubble && !current.idEx.meta.valid) {
        record.stages[static_cast<std::size_t>(PipelineStage::EX)].status = StageStatus::Bubble;
    }
    exBubble = signals.StallD && !redirect.valid;
    current = next;

    return record;
}
} // namespace rv32