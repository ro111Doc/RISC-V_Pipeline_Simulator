
#include "branch_predictor.h"

namespace rv32 {

namespace {

// RISC-V 条件分支 Opcode
constexpr uint8_t BRANCH_OPCODE = 0x63;

// 一位预测状态
constexpr uint8_t ONE_BIT_NOT_TAKEN = 0;
constexpr uint8_t ONE_BIT_TAKEN = 1;

// 二位饱和计数器状态
constexpr uint8_t STRONGLY_NOT_TAKEN = 0;
constexpr uint8_t WEAKLY_NOT_TAKEN = 1;
constexpr uint8_t WEAKLY_TAKEN = 2;
constexpr uint8_t STRONGLY_TAKEN = 3;

// BHT 和 BTB 使用相同的直接映射索引
std::size_t getIndex(uint32_t pc)
{
    return (pc >> 2) % BHT_SIZE;
}

// 根据预测模式取得未命中时的初始状态
uint8_t getInitialState(PredictorMode mode)
{
    switch (mode) {
        case PredictorMode::OneBit:
            return ONE_BIT_NOT_TAKEN;

        case PredictorMode::TwoBit:
            return PREDICTOR_INITIAL_STATE;

        case PredictorMode::StaticNotTaken:
        default:
            return ONE_BIT_NOT_TAKEN;
    }
}

// 根据原始机器码判断是否为条件分支
bool isConditionalBranch(uint32_t raw)
{
    const uint8_t opcode =
        static_cast<uint8_t>(raw & 0x7F);

    return opcode == BRANCH_OPCODE;
}

// 根据模式判断计数器当前是否预测跳转
bool predictTaken(
    PredictorMode mode,
    uint8_t counter
)
{
    if (mode == PredictorMode::StaticNotTaken) {
        return false;
    }

    if (mode == PredictorMode::OneBit) {
        return counter >= ONE_BIT_TAKEN;
    }

    // 二位计数器：10、11 预测跳转
    return counter >= WEAKLY_TAKEN;
}

} // anonymous namespace


// ============================================================
// 1. 重置预测器
// 清空 BHT、BTB，但保留当前预测模式
// ============================================================

void BranchPredictor::reset()
{
    for (auto& entry : bht) {
        entry.valid = false;
        entry.tag = 0;
        entry.counter = getInitialState(mode);
    }

    for (auto& entry : btb) {
        entry.valid = false;
        entry.tag = 0;
        entry.target = 0;
    }
}


// ============================================================
// 2. 设置预测模式
// 切换模式时清空历史，避免不同模式相互污染
// ============================================================

void BranchPredictor::setMode(PredictorMode newMode)
{
    mode = newMode;
    reset();
}


// ============================================================
// 3. 预测下一条 PC
//
// 仅对条件分支指令进行预测。
// JAL、JALR 不进入 BHT 预测。
// ============================================================

PredictionResult BranchPredictor::predict(
    uint32_t pc,
    uint32_t raw
) const
{
    PredictionResult result;

    // 默认顺序执行
    result.nextPC = pc + INSTRUCTION_SIZE;
    result.taken = false;
    result.predictionMade = false;
    result.btbHit = false;
    result.counter = 0;

    // 非条件分支不参与预测
    if (!isConditionalBranch(raw)) {
        return result;
    }

    result.predictionMade = true;

    // 静态不跳转
    if (mode == PredictorMode::StaticNotTaken) {
        result.taken = false;
        result.nextPC = pc + INSTRUCTION_SIZE;
        result.counter = ONE_BIT_NOT_TAKEN;

        return result;
    }

    const std::size_t index = getIndex(pc);

    // 默认使用当前模式的初始状态
    uint8_t counter = getInitialState(mode);

    // BHT 查找：必须同时匹配 valid 和完整 PC tag
    const BHTEntry& bhtEntry = bht[index];

    if (bhtEntry.valid && bhtEntry.tag == pc) {
        counter = bhtEntry.counter;
    }

    result.counter = counter;

    // 根据 BHT 状态得到预测方向
    result.taken = predictTaken(mode, counter);

    // 默认预测下一条为 PC + 4
    result.nextPC = pc + INSTRUCTION_SIZE;

    // 只有预测跳转时才查询 BTB
    if (result.taken) {

        const BTBEntry& btbEntry = btb[index];

        if (btbEntry.valid && btbEntry.tag == pc) {
            result.btbHit = true;
            result.nextPC = btbEntry.target;
        }
        else {
            // 方向预测为跳转，但 BTB 未命中。
            // 仍保留 taken 方向结果，目标地址暂时使用 PC+4。
            result.btbHit = false;
            result.nextPC = pc + INSTRUCTION_SIZE;
        }
    }

    return result;
}


// ============================================================
// 4. 更新预测器
//
// actualTaken：实际是否跳转
// actualTarget：实际跳转目标地址
//
// 静态不跳转模式不训练 BHT、BTB。
// ============================================================

void BranchPredictor::update(
    uint32_t pc,
    bool actualTaken,
    uint32_t actualTarget
)
{
    if (mode == PredictorMode::StaticNotTaken) {
        return;
    }

    const std::size_t index = getIndex(pc);

    BHTEntry& entry = bht[index];

    // 新分支进入表项时，使用对应模式的初始状态
    if (!entry.valid || entry.tag != pc) {
        entry.valid = true;
        entry.tag = pc;
        entry.counter = getInitialState(mode);
    }

    // ------------------------------
    // 一位预测器
    // ------------------------------

    if (mode == PredictorMode::OneBit) {

        entry.counter = actualTaken
            ? ONE_BIT_TAKEN
            : ONE_BIT_NOT_TAKEN;
    }

    // ------------------------------
    // 二位饱和计数器
    // ------------------------------

    else if (mode == PredictorMode::TwoBit) {

        if (actualTaken) {

            if (entry.counter < STRONGLY_TAKEN) {
                ++entry.counter;
            }
        }
        else {

            if (entry.counter > STRONGLY_NOT_TAKEN) {
                --entry.counter;
            }
        }
    }

    // ------------------------------
    // 更新 BTB
    // 只在实际跳转时记录目标地址
    // ------------------------------

    if (actualTaken) {

        BTBEntry& targetEntry = btb[index];

        targetEntry.valid = true;
        targetEntry.tag = pc;
        targetEntry.target = actualTarget;
    }
}


// ============================================================
// 5. 获取 BHT
// ============================================================

const std::array<BHTEntry, BHT_SIZE>&
BranchPredictor::getBHT() const
{
    return bht;
}


// ============================================================
// 6. 获取 BTB
// ============================================================

const std::array<BTBEntry, BTB_SIZE>&
BranchPredictor::getBTB() const
{
    return btb;
}

} // namespace rv32

