#pragma once
#include <cstdint>
#include "config.h"
#include "instruction.h"
#include "control_unit.h"

namespace rv32 {
class RegisterFile;
class InstructionMemory;
class DataMemory;
class HazardUnit;
class BranchPredictor;
struct CycleRecord;

struct InstructionMeta {
    bool valid = false;
    uint64_t instructionId = 0;
    uint32_t pc = 0;
    uint32_t pcPlus4 = 0;
    uint32_t raw = 0;
    uint32_t predictedNextPC = 0;
    bool predictedTaken = false;
    bool predictionMade = false;
};
struct IF_ID {
    InstructionMeta meta;
};
struct ID_EX {
    InstructionMeta meta;
    Instruction instruction;
    ControlSignals control;
    uint32_t regData1 = 0;
    uint32_t regData2 = 0;
};
struct EX_MEM {
    InstructionMeta meta;
    Instruction instruction;
    ControlSignals control;
    uint32_t aluResult = 0;
    uint32_t storeData = 0;
    bool branchTaken = false;
    uint32_t branchTarget = 0;
};
struct MEM_WB {
    InstructionMeta meta;
    Instruction instruction;
    ControlSignals control;
    uint32_t aluResult = 0;
    uint32_t memoryData = 0;
    uint32_t writeBackData = 0;
};
struct PipelineState {
    uint32_t pc = INITIAL_PC;
    IF_ID ifId;
    ID_EX idEx;
    EX_MEM exMem;
    MEM_WB memWb;
};
class Pipeline {
public:
    void reset();
    CycleRecord step(RegisterFile& registers,
        const InstructionMemory& instructionMemory,
        DataMemory& dataMemory,
        const HazardUnit& hazardUnit,
        BranchPredictor& predictor,
        const CPUConfig& config);
    const PipelineState& getState() const;
    bool isEmpty() const;
private:
    PipelineState current;
    PipelineState next;
    bool exBubble = false; // 上一周期暂停注入的气泡
    uint64_t cycle = 0;
    uint64_t nextInstructionId = 1;
};
} // namespace rv32
