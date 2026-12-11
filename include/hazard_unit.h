
#pragma once

#include <cstdint>

#include "pipeline.h"

namespace rv32 {

// ==================== ǰ����Դ ====================

enum class ForwardSource : uint8_t {
    Register = 0,
    MEM_WB   = 1,
    EX_MEM   = 2
};

// ==================== ð�տ����ź� ====================

struct HazardSignals {
    ForwardSource Forward1E =
        ForwardSource::Register;

    ForwardSource Forward2E =
        ForwardSource::Register;

    bool StallF = false;
    bool StallD = false;

    bool FlushD = false;
    bool FlushE = false;

    bool loadUseHazard = false;
    bool dataHazard = false;
    bool controlHazard = false;
};

// ==================== PC�ض�����Ϣ ====================

struct RedirectInfo {
    bool valid = false;

    uint32_t targetPC = 0;

    bool fromEX = false;

    bool mispredicted = false;
};

// ==================== ð�ռ�ⵥԪ ====================

class HazardUnit {
public:

    // �������ð�ղ�����ǰ�ݡ�ͣ���ź�
    HazardSignals detect(
        const PipelineState& state,
        const Instruction& decodedD,
        bool enableForwarding
    ) const;

    // �����ض�����Ϣ������ˢ��ͣ���ź�
   void applyRedirect(
    HazardSignals& hazardSignals,
    const RedirectInfo& redirect
) const;

private:

    // ѡ�������ǰ����Դ
    ForwardSource selectForwardSource(
        uint8_t sourceReg,
        const PipelineState& state
    ) const;

    // ���Load-useð��
    bool detectLoadUse(
        const PipelineState& state,
        const Instruction& decodedD
    ) const;

    // �ر�ǰ��ʱ�����δд�ص���������
    bool detectWithoutForwarding(
        const PipelineState& state,
        const Instruction& decodedD
    ) const;
};

} // namespace rv32

