#include "assembler.h"
#include "instruction.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace rv32 {

namespace {

using Tokens = std::vector<std::string>;
using LabelMap = std::unordered_map<std::string, uint32_t>;

struct ParsedLine {
    uint32_t pc;
    size_t lineNumber;
    Tokens tokens;
    std::string source;
};


// ==================================================
// 1. 字符串处理
// ==================================================

std::string trim(const std::string& text)
{
    size_t first = text.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return "";
    }

    size_t last = text.find_last_not_of(" \t\r\n");

    return text.substr(first, last - first + 1);
}


std::string lower(std::string text)
{
    for (char& c : text) {
        c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))
        );
    }

    return text;
}


std::string removeComment(std::string text)
{
    size_t pos = text.find('#');

    if (pos != std::string::npos) {
        text.erase(pos);
    }

    pos = text.find("//");

    if (pos != std::string::npos) {
        text.erase(pos);
    }

    pos = text.find(';');

    if (pos != std::string::npos) {
        text.erase(pos);
    }

    return trim(text);
}


Tokens tokenize(std::string text)
{
    for (char& c : text) {

        if (c == ',' || c == '(' || c == ')') {
            c = ' ';
        }
    }

    std::istringstream stream(text);

    Tokens tokens;
    std::string token;

    while (stream >> token) {
        tokens.push_back(token);
    }

    if (!tokens.empty()) {
        tokens[0] = lower(tokens[0]);
    }

    return tokens;
}


void requireCount(const Tokens& tokens, size_t count)
{
    if (tokens.size() != count) {
        throw std::runtime_error(
            "Incorrect operand count: " + tokens[0]
        );
    }
}


// ==================================================
// 2. 操作数解析
// ==================================================

int64_t parseNumber(const std::string& text)
{
    size_t used = 0;

    size_t start =
        (!text.empty() &&
        (text[0] == '-' || text[0] == '+')) ? 1 : 0;

    int base = 10;

    if (text.size() >= start + 2 &&
        text[start] == '0' &&
        (text[start + 1] == 'x' ||
         text[start + 1] == 'X')) {

        base = 16;
    }

    int64_t value;

    try {
        value = std::stoll(text, &used, base);
    } catch (...) {
        throw std::runtime_error(
            "Invalid immediate: " + text
        );
    }

    if (used != text.size()) {
        throw std::runtime_error(
            "Invalid immediate: " + text
        );
    }

    return value;
}


uint32_t parseRegister(const std::string& text)
{
    std::string name = lower(text);

    static const std::unordered_map<std::string, uint32_t>
        aliases = {

        {"zero", 0}, {"ra", 1},
        {"sp", 2},   {"gp", 3},
        {"tp", 4},   {"t0", 5},
        {"t1", 6},   {"t2", 7},

        {"s0", 8},   {"fp", 8},
        {"s1", 9},

        {"a0", 10},  {"a1", 11},
        {"a2", 12},  {"a3", 13},
        {"a4", 14},  {"a5", 15},
        {"a6", 16},  {"a7", 17},

        {"s2", 18},  {"s3", 19},
        {"s4", 20},  {"s5", 21},
        {"s6", 22},  {"s7", 23},
        {"s8", 24},  {"s9", 25},
        {"s10", 26}, {"s11", 27},

        {"t3", 28},  {"t4", 29},
        {"t5", 30},  {"t6", 31}
    };

    auto it = aliases.find(name);

    if (it != aliases.end()) {
        return it->second;
    }

    if (name.size() >= 2 && name[0] == 'x') {

        std::string digits = name.substr(1);

        bool valid = std::all_of(
            digits.begin(), digits.end(),
            [](unsigned char c) {
                return std::isdigit(c) != 0;
            }
        );

        if (valid) {

            int64_t index = parseNumber(digits);

            if (index >= 0 && index < 32) {
                return static_cast<uint32_t>(index);
            }
        }
    }

    throw std::runtime_error(
        "Invalid register: " + text
    );
}


void checkRange(
    int64_t value,
    int64_t minimum,
    int64_t maximum)
{
    if (value < minimum || value > maximum) {

        throw std::runtime_error(
            "Immediate out of range: " +
            std::to_string(value)
        );
    }
}


int64_t resolveOffset(
    const std::string& operand,
    uint32_t pc,
    const LabelMap& labels)
{
    auto it = labels.find(operand);

    if (it != labels.end()) {

        return static_cast<int64_t>(it->second)
             - static_cast<int64_t>(pc);
    }

    // 数字操作数直接视为相对偏移量
    return parseNumber(operand);
}


bool validLabel(const std::string& label)
{
    if (label.empty()) {
        return false;
    }

    unsigned char first = label[0];

    if (!std::isalpha(first) &&
        first != '_' && first != '.') {

        return false;
    }

    for (unsigned char c : label) {

        if (!std::isalnum(c) &&
            c != '_' && c != '.') {

            return false;
        }
    }

    return true;
}


// ==================================================
// 3. 六种指令格式的编码函数
// ==================================================

uint32_t encodeR(
    uint32_t opcode,
    uint32_t rd,
    uint32_t funct3,
    uint32_t rs1,
    uint32_t rs2,
    uint32_t funct7)
{
    return (funct7 << 25)
         | (rs2 << 20)
         | (rs1 << 15)
         | (funct3 << 12)
         | (rd << 7)
         | opcode;
}


uint32_t encodeI(
    uint32_t opcode,
    uint32_t rd,
    uint32_t funct3,
    uint32_t rs1,
    int64_t imm)
{
    checkRange(imm, -2048, 2047);

    uint32_t value =
        static_cast<uint32_t>(imm) & 0xFFF;

    return (value << 20)
         | (rs1 << 15)
         | (funct3 << 12)
         | (rd << 7)
         | opcode;
}


uint32_t encodeS(
    uint32_t funct3,
    uint32_t rs1,
    uint32_t rs2,
    int64_t imm)
{
    checkRange(imm, -2048, 2047);

    uint32_t value =
        static_cast<uint32_t>(imm) & 0xFFF;

    return ((value >> 5) << 25)
         | (rs2 << 20)
         | (rs1 << 15)
         | (funct3 << 12)
         | ((value & 0x1F) << 7)
         | 0x23;
}


uint32_t encodeB(
    uint32_t funct3,
    uint32_t rs1,
    uint32_t rs2,
    int64_t imm)
{
    checkRange(imm, -4096, 4094);

    if (imm % 2 != 0) {
        throw std::runtime_error(
            "Branch offset must be even"
        );
    }

    uint32_t value =
        static_cast<uint32_t>(imm) & 0x1FFF;

    return (((value >> 12) & 1) << 31)
         | (((value >> 5) & 0x3F) << 25)
         | (rs2 << 20)
         | (rs1 << 15)
         | (funct3 << 12)
         | (((value >> 1) & 0xF) << 8)
         | (((value >> 11) & 1) << 7)
         | 0x63;
}


uint32_t encodeU(
    uint32_t opcode,
    uint32_t rd,
    int64_t imm)
{
    checkRange(imm, -524288, 1048575);

    uint32_t value =
        static_cast<uint32_t>(imm) & 0xFFFFF;

    return (value << 12)
         | (rd << 7)
         | opcode;
}


uint32_t encodeJ(uint32_t rd, int64_t imm)
{
    checkRange(imm, -1048576, 1048574);

    if (imm % 2 != 0) {
        throw std::runtime_error(
            "Jump offset must be even"
        );
    }

    uint32_t value =
        static_cast<uint32_t>(imm) & 0x1FFFFF;

    return (((value >> 20) & 1) << 31)
         | (((value >> 1) & 0x3FF) << 21)
         | (((value >> 11) & 1) << 20)
         | (((value >> 12) & 0xFF) << 12)
         | (rd << 7)
         | 0x6F;
}


// ==================================================
// 4. 伪指令展开
// ==================================================

std::vector<Tokens> expandPseudo(const Tokens& t)
{
    const std::string& op = t[0];

    if (op == "nop") {

        requireCount(t, 1);

        return {{"addi", "x0", "x0", "0"}};
    }

    if (op == "mv") {

        requireCount(t, 3);

        return {{"addi", t[1], t[2], "0"}};
    }

    if (op == "li") {

        requireCount(t, 3);

        int64_t value = parseNumber(t[2]);

        checkRange(
            value, -2147483648LL, 4294967295LL
        );

        // 将32位无符号表示转换为有符号数值
        if (value > 2147483647LL) {
            value -= 4294967296LL;
        }

        // 12位立即数可以直接使用 ADDI
        if (value >= -2048 && value <= 2047) {

            return {{
                "addi", t[1], "x0",
                std::to_string(value)
            }};
        }

        // 大立即数拆分为 LUI + ADDI
        int64_t low =
            static_cast<uint32_t>(value) & 0xFFF;

        if (low >= 2048) {
            low -= 4096;
        }

        int64_t high = (value - low) / 4096;

        return {
            {
                "lui", t[1],
                std::to_string(high)
            },
            {
                "addi", t[1], t[1],
                std::to_string(low)
            }
        };
    }

    if (op == "j") {

        requireCount(t, 2);

        return {{"jal", "x0", t[1]}};
    }

    if (op == "jr") {

        requireCount(t, 2);

        return {{"jalr", "x0", "0", t[1]}};
    }

    if (op == "ret") {

        requireCount(t, 1);

        return {{"jalr", "x0", "0", "x1"}};
    }

    if (op == "beqz" || op == "bnez") {

        requireCount(t, 3);

        return {{
            op == "beqz" ? "beq" : "bne",
            t[1], "x0", t[2]
        }};
    }

    if (op == "not") {

        requireCount(t, 3);

        return {{"xori", t[1], t[2], "-1"}};
    }

    if (op == "neg") {

        requireCount(t, 3);

        return {{"sub", t[1], "x0", t[2]}};
    }

    // JAL label 默认使用 x1 保存返回地址
    if (op == "jal" && t.size() == 2) {

        return {{"jal", "x1", t[1]}};
    }

    return {t};
}


// ==================================================
// 5. 单条真实指令编码
// ==================================================

uint32_t encodeInstruction(
    const Tokens& t,
    uint32_t pc,
    const LabelMap& labels)
{
    const std::string& op = t[0];

    // R 型指令的 funct3 和 funct7
    struct RCode {
        uint32_t funct3;
        uint32_t funct7;
    };

    static const std::unordered_map<std::string, RCode>
        rTable = {

        {"add",  {0, 0x00}},
        {"sub",  {0, 0x20}},
        {"sll",  {1, 0x00}},
        {"slt",  {2, 0x00}},
        {"sltu", {3, 0x00}},
        {"xor",  {4, 0x00}},
        {"srl",  {5, 0x00}},
        {"sra",  {5, 0x20}},
        {"or",   {6, 0x00}},
        {"and",  {7, 0x00}}
    };

    auto r = rTable.find(op);

    if (r != rTable.end()) {

        requireCount(t, 4);

        return encodeR(
            0x33,
            parseRegister(t[1]),
            r->second.funct3,
            parseRegister(t[2]),
            parseRegister(t[3]),
            r->second.funct7
        );
    }


    // I 型算术及逻辑指令
    static const std::unordered_map<std::string, uint32_t>
        iTable = {

        {"addi",  0},
        {"slti",  2},
        {"sltiu", 3},
        {"xori",  4},
        {"ori",   6},
        {"andi",  7}
    };

    auto i = iTable.find(op);

    if (i != iTable.end()) {

        requireCount(t, 4);

        return encodeI(
            0x13,
            parseRegister(t[1]),
            i->second,
            parseRegister(t[2]),
            parseNumber(t[3])
        );
    }


    // I 型移位指令
    if (op == "slli" ||
        op == "srli" ||
        op == "srai") {

        requireCount(t, 4);

        int64_t shamt = parseNumber(t[3]);

        checkRange(shamt, 0, 31);

        uint32_t funct3 =
            op == "slli" ? 1 : 5;

        if (op == "srai") {
            shamt |= 0x400;
        }

        return encodeI(
            0x13,
            parseRegister(t[1]),
            funct3,
            parseRegister(t[2]),
            shamt
        );
    }


    // Load 指令
    static const std::unordered_map<std::string, uint32_t>
        loadTable = {

        {"lb",  0},
        {"lh",  1},
        {"lw",  2},
        {"lbu", 4},
        {"lhu", 5}
    };

    auto load = loadTable.find(op);

    if (load != loadTable.end()) {

        requireCount(t, 4);

        // lw rd, imm(rs1)
        return encodeI(
            0x03,
            parseRegister(t[1]),
            load->second,
            parseRegister(t[3]),
            parseNumber(t[2])
        );
    }


    // Store 指令
    static const std::unordered_map<std::string, uint32_t>
        storeTable = {

        {"sb", 0},
        {"sh", 1},
        {"sw", 2}
    };

    auto store = storeTable.find(op);

    if (store != storeTable.end()) {

        requireCount(t, 4);

        // sw rs2, imm(rs1)
        return encodeS(
            store->second,
            parseRegister(t[3]),
            parseRegister(t[1]),
            parseNumber(t[2])
        );
    }


    // B 型条件分支指令
    static const std::unordered_map<std::string, uint32_t>
        branchTable = {

        {"beq",  0},
        {"bne",  1},
        {"blt",  4},
        {"bge",  5},
        {"bltu", 6},
        {"bgeu", 7}
    };

    auto branch = branchTable.find(op);

    if (branch != branchTable.end()) {

        requireCount(t, 4);

        return encodeB(
            branch->second,
            parseRegister(t[1]),
            parseRegister(t[2]),
            resolveOffset(t[3], pc, labels)
        );
    }


    // U 型指令
    if (op == "lui" || op == "auipc") {

        requireCount(t, 3);

        return encodeU(
            op == "lui" ? 0x37 : 0x17,
            parseRegister(t[1]),
            parseNumber(t[2])
        );
    }


    // J 型指令
    if (op == "jal") {

        requireCount(t, 3);

        return encodeJ(
            parseRegister(t[1]),
            resolveOffset(t[2], pc, labels)
        );
    }


    // JALR 指令
    if (op == "jalr") {

        requireCount(t, 4);

        // jalr rd, imm(rs1)
        return encodeI(
            0x67,
            parseRegister(t[1]),
            0,
            parseRegister(t[3]),
            parseNumber(t[2])
        );
    }

    throw std::runtime_error(
        "Unsupported instruction: " + op
    );
}

} // anonymous namespace


// ==================================================
// 6. 汇编主函数：两遍扫描
// ==================================================

AssemblyResult Assembler::assemble(
    const std::string& source) const
{
    AssemblyResult result;

    LabelMap labels;

    std::vector<ParsedLine> instructions;

    std::istringstream stream(source);

    std::string line;

    uint32_t pc = 0;
    size_t lineNumber = 0;


    // ==============================================
    // 第一遍扫描：标签识别与伪指令展开
    // ==============================================

    while (std::getline(stream, line)) {

        ++lineNumber;

        line = removeComment(line);

        if (line.empty()) {
            continue;
        }

        try {

            // 允许标签与指令出现在同一行
            size_t colon;

            while ((colon = line.find(':'))
                    != std::string::npos) {

                std::string label =
                    trim(line.substr(0, colon));

                if (!validLabel(label)) {

                    throw std::runtime_error(
                        "Invalid label: " + label
                    );
                }

                if (labels.count(label)) {

                    throw std::runtime_error(
                        "Duplicate label: " + label
                    );
                }

                labels[label] = pc;

                line = trim(
                    line.substr(colon + 1)
                );
            }

            if (line.empty()) {
                continue;
            }

            // 支持简单的 .text 段标记
            if (line == ".text") {
                continue;
            }

            Tokens tokens = tokenize(line);

            if (tokens.empty()) {
                continue;
            }

            auto expanded = expandPseudo(tokens);

            for (const auto& instruction : expanded) {

                instructions.push_back({
                    pc,
                    lineNumber,
                    instruction,
                    line
                });

                pc += 4;
            }

        } catch (const std::exception& e) {

            result.errors.push_back(
                "Line " +
                std::to_string(lineNumber) +
                ": " + e.what()
            );
        }
    }

    if (!result.errors.empty()) {
        return result;
    }


    // ==============================================
    // 第二遍扫描：生成32位机器码
    // ==============================================

    for (const auto& item : instructions) {

        try {

            uint32_t raw = encodeInstruction(
                item.tokens,
                item.pc,
                labels
            );

            result.machineCode.push_back(raw);

            result.sourceLines.push_back(
                item.source
            );

        } catch (const std::exception& e) {

            result.errors.push_back(
                "Line " +
                std::to_string(item.lineNumber) +
                ": " + e.what()
            );
        }
    }


    // 汇编失败时不保留不完整的机器码
    if (!result.errors.empty()) {

        result.machineCode.clear();
        result.sourceLines.clear();

        return result;
    }

    result.success = true;

    return result;
}

} // namespace rv32
