#ifndef RV32_ASSEMBLER_H
#define RV32_ASSEMBLER_H

#include <cstdint>
#include <string>
#include <vector>

namespace rv32 {

// 汇编结果
struct AssemblyResult {

    // 汇编是否成功
    bool success = false;

    // 生成的32位机器码
    std::vector<uint32_t> machineCode;

    // 每条机器码对应的源指令
    std::vector<std::string> sourceLines;

    // 汇编错误信息
    std::vector<std::string> errors;
};


// 汇编器
class Assembler {
public:

    // 将汇编源程序转换为机器码
    AssemblyResult assemble(
        const std::string& source
    ) const;
};

} // namespace rv32

#endif
