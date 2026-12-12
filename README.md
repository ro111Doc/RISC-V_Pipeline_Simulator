<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:00599C,50:283272,100:41CD52&height=120&section=header" width="100%" />

# RISC-V Pipeline Simulator

### 基于 C++ 的 RISC-V 五级流水线模拟器设计与性能优化

**C++17 · RV32I · Five-Stage Pipeline · Dynamic Branch Prediction · Qt Visualization**

*Explore the datapath. Understand the hazards. Optimize the pipeline.*

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" />
  <img src="https://img.shields.io/badge/RISC--V-RV32I-283272?style=for-the-badge&logo=riscv&logoColor=white" />
  <img src="https://img.shields.io/badge/Qt-6.8.3-41CD52?style=for-the-badge&logo=qt&logoColor=white" />
  <img src="https://img.shields.io/badge/CMake-Build-064F8C?style=for-the-badge&logo=cmake&logoColor=white" />
</p>

<p>
  <img src="https://img.shields.io/badge/Instructions-37-2563EB?style=flat-square" />
  <img src="https://img.shields.io/badge/Pipeline-5%20Stages-F59E0B?style=flat-square" />
  <img src="https://img.shields.io/badge/Run%20Modes-4-8B5CF6?style=flat-square" />
  <img src="https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square" />
  <img src="https://img.shields.io/badge/Status-Completed-22C55E?style=flat-square" />
</p>

<p>
  <img src="https://img.shields.io/github/stars/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator?style=social" />
  <img src="https://img.shields.io/github/forks/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator?style=social" />
  <img src="https://img.shields.io/github/last-commit/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator?style=flat-square" />
  <img src="https://img.shields.io/github/repo-size/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator?style=flat-square" />
</p>

<p>
  <a href="#overview">项目简介</a> ·
  <a href="#features">核心功能</a> ·
  <a href="#architecture">系统架构</a> ·
  <a href="#pipeline">流水线设计</a> ·
  <a href="#optimization">冒险与优化</a>
</p>

<p>
  <a href="#demonstration">运行演示</a> ·
  <a href="#benchmark">性能分析</a> ·
  <a href="#structure">工程目录</a> ·
  <a href="#quick-start">快速开始</a> ·
  <a href="#contributors">贡献者</a>
</p>

</div>

---

<a name="overview"></a>

## 📖 项目简介 | Overview

本项目是一个基于 **C++17 与 Qt6** 开发的 RISC-V 五级流水线模拟器，面向计算机体系结构课程学习、处理器运行机制研究及流水线性能分析。

项目以经典 RV32I 五级流水线为基础，从汇编源程序出发，自主实现指令编码、指令译码、控制信号生成、算术逻辑运算、访存操作及流水线周期调度，并进一步引入数据前递、冒险检测、流水线暂停与冲刷、动态分支预测等优化机制。

通过 Qt 图形化交互界面，将抽象的处理器内部执行过程转化为可观察的流水线时序图、寄存器状态、存储器数据和性能统计结果。

项目主要围绕三个核心问题展开：

- **Instruction Processing**：如何将汇编指令转换为处理器能够识别的机器指令？
- **Pipeline Simulation**：如何使用顺序执行的 C++ 程序模拟五个流水线阶段的并行工作？
- **Performance Optimization**：如何保证指令执行正确性，并降低数据冒险与控制冒险带来的性能损失？

> 不仅让程序正确运行，更让每一条指令的执行过程清晰可见。

### 🖥️ 软件主界面

<div align="center">

<img src="./screenshots/%E8%BD%AF%E4%BB%B6%E4%B8%BB%E7%95%8C%E9%9D%A2.png" alt="RISC-V Pipeline Simulator Main Interface" width="100%" />

<sub>Figure 1. RISC-V 五级流水线模拟器图形化主界面</sub>

</div>

软件采用深色主题设计，将汇编代码编辑、机器码展示、流水线动态可视化、事件日志、寄存器与存储器状态以及性能统计集成在同一界面中。

---

<a name="features"></a>

## ✨ 核心功能 | Features

<table>
<tr>
<td width="50%" valign="top">

### 🧩 Processor Core

**处理器核心**

- 自主实现两遍扫描汇编器
- 支持 37 条常用 RV32I 指令
- 支持六种基本指令编码格式
- 指令译码与反汇编
- ALU 运算与控制信号生成
- 32 个通用寄存器
- 独立指令与数据存储器

</td>
<td width="50%" valign="top">

### 🔄 Pipeline Simulation

**五级流水线模拟**

- IF / ID / EX / MEM / WB
- 四组流水线寄存器
- Current / Next 双状态调度
- 单周期推进与连续执行
- 指令有效位与动态编号
- 流水线气泡与排空处理
- 同周期寄存器先写后读

</td>
</tr>
<tr>
<td width="50%" valign="top">

### 🚀 Pipeline Optimization

**流水线冒险与优化**

- RAW 数据冒险检测
- EX/MEM 与 MEM/WB 前递
- Load-Use 冒险处理
- 流水线暂停与气泡插入
- 错误路径指令冲刷
- PC 重定向与优先级控制
- 一位与二位动态分支预测
- BHT 与 BTB 预测结构

</td>
<td width="50%" valign="top">

### 📊 Visualization & Analysis

**可视化与性能分析**

- Qt 图形化交互界面
- 汇编代码与机器码展示
- 流水线动态时序图
- 寄存器与存储器状态监控
- 冒险处理事件日志
- CPI、IPC 与周期数统计
- 四种运行模式性能对比
- 执行结果一致性验证

</td>
</tr>
</table>

### 项目性能亮点

<div align="center">

<table>
<tr>
<td align="center" width="25%">
<h2>37</h2>
RV32I 常用指令
</td>
<td align="center" width="25%">
<h2>5</h2>
流水线阶段
</td>
<td align="center" width="25%">
<h2>42.11%</h2>
循环测试周期降幅
</td>
<td align="center" width="25%">
<h2>1.727×</h2>
循环测试加速比
</td>
</tr>
</table>

<sub>性能数据来自项目循环访存与分支预测对照实验。</sub>

</div>

---

<a name="architecture"></a>

## 🏗️ 系统架构 | Architecture

### 01 · Overall Architecture

项目采用模块化、分层式设计，将整个模拟器划分为用户交互层、系统管理层、核心执行层以及优化与分析层。

```mermaid
flowchart TB

    subgraph UI["用户交互层 · User Interface"]
        direction LR
        MAIN["MainWindow<br/>汇编输入 · 执行控制"]
        WIDGET["PipelineWidget<br/>动态时序 · 性能展示"]
        MAIN --> WIDGET
    end

    subgraph SYSTEM["系统管理层 · System Management"]
        direction LR
        ASM["Assembler<br/>汇编器"]
        CPU["CPU<br/>统一调度与状态管理"]
        ASM -->|机器码装载| CPU
    end

    subgraph CORE["核心执行层 · Processor Core"]

        direction TB

        subgraph PIPE["Pipeline · 五级流水线"]
            direction LR
            IF["IF<br/>取指"]
            ID["ID<br/>译码"]
            EX["EX<br/>执行"]
            MEM["MEM<br/>访存"]
            WB["WB<br/>写回"]

            IF --> ID --> EX --> MEM --> WB
        end

        IM["Instruction Memory<br/>指令存储器"]
        DEC["Instruction Decoder<br/>指令译码器"]
        CU["Control Unit<br/>控制单元"]
        ALU["ALU<br/>算术逻辑单元"]
        REG["Register File<br/>寄存器组"]
        DM["Data Memory<br/>数据存储器"]

        IM --> IF
        ID --> DEC
        ID --> CU
        REG --> ID
        EX --> ALU
        MEM <--> DM
        WB --> REG
    end

    subgraph OPT["优化与分析层 · Optimization and Analysis"]
        direction LR
        HAZ["Hazard Unit<br/>冒险检测与处理"]
        BP["Branch Predictor<br/>动态分支预测"]
        STAT["Statistics<br/>性能统计与分析"]
    end

    MAIN -->|汇编源程序| ASM
    MAIN -->|执行控制| CPU
    CPU -->|周期调度| PIPE
    CPU -->|状态快照| MAIN

    PIPE <-->|冒险控制信号| HAZ
    PIPE <-->|预测与更新| BP
    PIPE -->|周期记录| CPU
    CPU --> STAT

    style UI fill:#E3F2FD,stroke:#64B5F6,color:#1565C0
    style SYSTEM fill:#EDE7F6,stroke:#9575CD,color:#512DA8
    style CORE fill:#EFF6FF,stroke:#60A5FA,color:#1E40AF
    style PIPE fill:#DBEAFE,stroke:#93C5FD,color:#1E3A8A
    style OPT fill:#E8F5E9,stroke:#81C784,color:#2E7D32

    classDef stage fill:#BFDBFE,stroke:#3B82F6,color:#1E3A8A
    classDef component fill:#F1F5F9,stroke:#94A3B8,color:#334155
    classDef optimize fill:#BBF7D0,stroke:#22C55E,color:#166534

    class IF,ID,EX,MEM,WB stage
    class IM,DEC,CU,ALU,REG,DM component
    class HAZ,BP,STAT optimize
```

### 02 · Architecture Layers

| 层级 | 主要模块 | 功能定位 |
| :--- | :--- | :--- |
| 用户交互层 | MainWindow、PipelineWidget | 汇编输入、执行控制、流水线状态展示及性能对比 |
| 系统管理层 | Assembler、CPU | 汇编转换、机器码装载、CPU 调度与状态管理 |
| 核心执行层 | Pipeline、Decoder、ALU、Control Unit、Register File、Memory | 模拟处理器内部的数据通路与指令执行 |
| 优化与分析层 | Hazard Unit、Branch Predictor、Statistics | 冒险处理、动态预测及性能量化分析 |

核心模拟器与 Qt 图形界面相互解耦，使处理器逻辑能够独立于图形界面进行编译、测试和功能扩展。

### 03 · Module Responsibilities

| 模块 | 对应文件 | 主要职责 |
| :--- | :--- | :--- |
| Assembler | [`assembler.cpp`](src/assembler.cpp) | 汇编解析、标签处理与机器码生成 |
| Instruction | [`instruction.cpp`](src/instruction.cpp) | 指令字段提取、译码与反汇编 |
| Control Unit | [`control_unit.cpp`](src/control_unit.cpp) | 根据指令类型生成控制信号 |
| ALU | [`alu.cpp`](src/alu.cpp) | 算术逻辑运算与分支条件判断 |
| Register File | [`registers.cpp`](src/registers.cpp) | 通用寄存器读写与 x0 恒零维护 |
| Memory | [`memory.cpp`](src/memory.cpp) | 指令存储、数据存储与访存操作 |
| Pipeline | [`pipeline.cpp`](src/pipeline.cpp) | 五级流水线调度与周期状态更新 |
| CPU | [`cpu.cpp`](src/cpu.cpp) | 模拟器统一管理与执行控制 |
| Hazard Unit | [`hazard_unit.cpp`](src/hazard_unit.cpp) | 冒险检测、前递来源选择与控制信号生成 |
| Branch Predictor | [`branch_predictor.cpp`](src/branch_predictor.cpp) | 分支方向预测、目标地址预测与历史状态更新 |
| Statistics | [`statistics.cpp`](src/statistics.cpp) | 周期记录与性能指标统计 |
| MainWindow | [`mainwindow.cpp`](gui/mainwindow.cpp) | Qt 主窗口与用户交互 |
| PipelineWidget | [`pipeline_widget.cpp`](gui/pipeline_widget.cpp) | 流水线动态绘制与性能可视化 |

---

## 🔧 指令处理机制 | Instruction Processing

### 01 · Two-Pass Assembler

项目自主实现两遍扫描汇编器，将 RISC-V 汇编源程序转换为标准的 32 位机器指令。

```mermaid
flowchart TD

    A["Assembler::assemble()"]

    subgraph FIRST["第一遍扫描 · 文本处理与地址分配"]
        direction LR
        F1["removeComment()<br/>去除注释"]
        F2["labels[label] = pc<br/>标签地址映射"]
        F3["tokenize()<br/>指令分词"]
        F4["expandPseudo()<br/>伪指令展开"]

        F1 --> F2 --> F3 --> F4
    end

    subgraph SECOND["第二遍扫描 · 操作数解析与机器码编码"]
        direction LR
        S1["encodeInstruction()<br/>识别指令类型"]
        S2["parseRegister()<br/>解析操作数"]
        S3["resolveOffset()<br/>计算分支偏移"]
        S4["encodeR/I/S/B/U/J<br/>指令格式编码"]

        S1 --> S2 --> S3 --> S4
    end

    RESULT["AssemblyResult<br/>机器码 · 源代码映射 · 错误信息"]

    A --> FIRST
    FIRST --> SECOND
    SECOND --> RESULT

    style FIRST fill:#E3F2FD,stroke:#64B5F6,color:#1565C0
    style SECOND fill:#EDE7F6,stroke:#9575CD,color:#512DA8
    style RESULT fill:#DCFCE7,stroke:#4ADE80,color:#166534
```

第一遍扫描完成标签地址分配、文本处理和伪指令展开，为后续指令编码建立地址映射。

第二遍扫描根据指令类型解析寄存器、立即数及跳转偏移量，调用对应的编码函数生成机器码。

### 02 · Instruction Encoding & Decoding

以 R 型指令 `add x3, x1, x2` 为例：

```text
Assembly Instruction
──────────────────────────────────────────────────────

    add x3, x1, x2

                     ↓ Encoding

Machine Code
──────────────────────────────────────────────────────

    0x002081B3

                     ↓ Decoding

 31     25 24   20 19   15 14    12 11    7 6       0
┌─────────┬───────┬───────┬────────┬───────┬─────────┐
│ funct7  │  rs2  │  rs1  │ funct3 │  rd   │ opcode  │
├─────────┼───────┼───────┼────────┼───────┼─────────┤
│ 0000000 │ 00010 │ 00001 │  000   │ 00011 │ 0110011 │
└─────────┴───────┴───────┴────────┴───────┴─────────┘

    InstructionType = ADD
    rs1             = x1
    rs2             = x2
    rd              = x3
```

编码阶段通过移位与按位或操作，将各指令字段组合为 32 位机器码。

译码阶段通过移位与掩码操作提取 `opcode`、`funct3`、`funct7`、`rs1`、`rs2` 和 `rd`，并进一步确定具体指令类型及操作数使用情况。

### 03 · Control Signal Generation

对于执行特征相同的指令，项目采用公共控制逻辑封装，减少重复代码。

例如 ADD 与 SUB 均属于 R 型算术指令，可以复用相同的寄存器读写与操作数选择逻辑，仅修改 ALU 运算类型。

| Control Signal | ADD | SUB |
| :--- | :---: | :---: |
| RegRead | 11（二进制） | 11（二进制） |
| RegWrite | 1 | 1 |
| AluSrc1 | Register | Register |
| AluSrc2 | Register | Register |
| AluContrl | ADD | SUB |
| MemRead | 0 | 0 |
| MemWrite | 0 | 0 |

这种设计将指令语义与底层执行控制相分离，提高了控制模块的可维护性与可扩展性。

---

## 📚 指令集支持 | Instruction Set

项目支持 RV32I 中的 37 条常用指令，覆盖六种基本指令格式。

| Format | Instructions | Count |
| :---: | :--- | :---: |
| R-Type | ADD、SUB、SLL、SLT、SLTU、XOR、SRL、SRA、OR、AND | 10 |
| I-Type | ADDI、SLTI、SLTIU、XORI、ORI、ANDI、SLLI、SRLI、SRAI、LB、LH、LW、LBU、LHU、JALR | 15 |
| S-Type | SB、SH、SW | 3 |
| B-Type | BEQ、BNE、BLT、BGE、BLTU、BGEU | 6 |
| U-Type | LUI、AUIPC | 2 |
| J-Type | JAL | 1 |
| **Total** | **RV32I Instruction Subset** | **37** |

项目采用 32 位定长指令编码，正常顺序执行时 PC 按 4 字节递增。

---

<a name="pipeline"></a>

## 🔄 五级流水线设计 | Pipeline Design

### 01 · Five-Stage Datapath

五级流水线是整个模拟器的核心。

每条指令依次经过 IF、ID、EX、MEM 和 WB 五个阶段，不同指令可以在同一个周期内分别占据不同的流水线阶段。

```mermaid
flowchart LR

    IF["IF<br/>Instruction Fetch"]
    FD["IF/ID"]
    ID["ID<br/>Instruction Decode"]
    DE["ID/EX"]
    EX["EX<br/>Execute"]
    EM["EX/MEM"]
    MEM["MEM<br/>Memory Access"]
    MW["MEM/WB"]
    WB["WB<br/>Write Back"]

    IF --> FD --> ID --> DE --> EX --> EM --> MEM --> MW --> WB

    EM -.->|Forwarding| EX
    MW -.->|Forwarding| EX

    classDef stage fill:#DBEAFE,stroke:#3B82F6,color:#1E3A8A
    classDef preg fill:#FEF3C7,stroke:#F59E0B,color:#92400E

    class IF,ID,EX,MEM,WB stage
    class FD,DE,EM,MW preg
```

| 阶段 | 主要操作 | 对应函数 |
| :---: | :--- | :--- |
| IF | 根据 PC 读取指令机器码 | `fetchStage()` |
| ID | 指令译码、读取寄存器、生成控制信号 | `decodeStage()` |
| EX | ALU 运算、地址计算、分支条件判断 | `executeStage()` |
| MEM | 数据存储器访问、符号扩展与写回数据选择 | `memoryStage()` |
| WB | 将有效结果写入目的寄存器 | `writeBackStage()` |

### 02 · Pipeline Registers

相邻流水线阶段之间设置四组流水线寄存器，用于保存指令执行过程中产生的数据和控制信息。

```text
PipelineState
│
├── pc
│
├── IF_ID
│   └── InstructionMeta
│       ├── valid
│       ├── instructionId
│       ├── pc / pcPlus4
│       ├── raw
│       └── prediction information
│
├── ID_EX
│   ├── InstructionMeta
│   ├── Instruction
│   ├── ControlSignals
│   ├── regData1
│   └── regData2
│
├── EX_MEM
│   ├── InstructionMeta
│   ├── Instruction
│   ├── ControlSignals
│   ├── aluResult
│   ├── storeData
│   └── branch information
│
└── MEM_WB
    ├── InstructionMeta
    ├── Instruction
    ├── ControlSignals
    ├── aluResult
    ├── memoryData
    └── writeBackData
```

| 流水线寄存器 | 主要保存内容 |
| :--- | :--- |
| IF/ID | PC、机器码、有效位及指令元信息 |
| ID/EX | 译码结果、控制信号及源操作数快照 |
| EX/MEM | ALU 运算结果、存储数据及分支判定结果 |
| MEM/WB | 访存结果、最终写回数据及控制信息 |

每条指令通过 `InstructionMeta` 保存有效状态、动态指令编号、PC、机器码及预测信息，为流水线跟踪、冒险检测与图形化展示提供统一的数据基础。

### 03 · Current / Next 双状态调度

真实硬件中的五级流水线可以并行工作，而 C++ 程序中的函数通常按照顺序执行。

如果直接修改当前流水线寄存器，后执行的阶段可能读取到本周期刚刚生成的新状态，导致一条指令在同一个周期内跨越多个流水线阶段。

为解决这一问题，项目采用 `current` 与 `next` 双状态机制。

```mermaid
flowchart LR

    subgraph CURRENT["Current · 当前周期"]
        direction TB
        C1["IF/ID"]
        C2["ID/EX"]
        C3["EX/MEM"]
        C4["MEM/WB"]
    end

    subgraph EXECUTE["Stage Processing"]
        direction TB
        E1["ID"]
        E2["EX"]
        E3["MEM"]
        E4["WB"]
    end

    subgraph NEXT["Next · 下一周期"]
        direction TB
        N1["ID/EX"]
        N2["EX/MEM"]
        N3["MEM/WB"]
        N4["Register File"]
    end

    C1 --> E1 --> N1
    C2 --> E2 --> N2
    C3 --> E3 --> N3
    C4 --> E4 --> N4

    NEXT --> COMMIT["统一提交<br/>current = next"]
    COMMIT -.->|Next Cycle| CURRENT

    style CURRENT fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style EXECUTE fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
    style NEXT fill:#DCFCE7,stroke:#4ADE80,color:#166534
    style COMMIT fill:#FEF3C7,stroke:#F59E0B,color:#92400E
```

所有阶段基于当前周期的流水线寄存器进行计算，将新的流水线状态写入 `next`，并在周期结束时统一提交。

```cpp
// Simplified pipeline state update

PipelineState current;
PipelineState next;

// Read pipeline registers from current.
// Write new pipeline register values into next.

// Commit at the end of the cycle.
current = next;
```

这一机制在软件层面模拟了硬件流水线在时钟边沿进行同步状态更新的过程。

### 04 · Why Execute WB Before ID?

> 明明是五级流水线，为什么代码中需要优先执行 WB 阶段？

考虑以下四条指令：

```assembly
addi x1, x0, 10
addi x4, x0, 40
addi x5, x0, 50
add  x2, x1, x1
```

| Instruction | C1 | C2 | C3 | C4 | C5 | C6 | C7 | C8 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| addi x1,x0,10 | IF | ID | EX | MEM | **WB** | | | |
| addi x4,x0,40 | | IF | ID | EX | MEM | WB | | |
| addi x5,x0,50 | | | IF | ID | EX | MEM | WB | |
| add x2,x1,x1 | | | | IF | **ID** | EX | MEM | WB |

在第 5 个周期，第一条指令正在写回 x1，而第四条指令正在读取 x1。

如果 ID 阶段先于 WB 阶段执行，第四条指令可能读取到寄存器中的旧值。等到下一周期进入 EX 时，第一条指令已经离开流水线，常规前递路径也无法再提供其结果。

因此，项目优先执行 WB 阶段，使同周期的寄存器访问满足先写后读的时序要求。

| 设计机制 | 解决的问题 |
| :--- | :--- |
| Current / Next | 隔离流水线寄存器的新旧状态 |
| WB 优先执行 | 保证同周期寄存器先写后读 |
| Data Forwarding | 解决尚未写回结果的 EX 阶段数据依赖 |

三种机制相互配合，共同保证流水线执行的正确性。

---

<a name="optimization"></a>

## 🧠 冒险处理与性能优化 | Hazard Handling

### 01 · Hazard Detection

流水线中多条指令同时推进，后续指令需要的信息可能尚未由前面的指令产生，从而形成流水线冒险。

| 冒险类型 | 产生原因 | 处理方式 |
| :--- | :--- | :--- |
| Structural Hazard | 不同阶段竞争相同硬件资源 | 独立指令与数据存储器 |
| RAW Data Hazard | 后续指令读取尚未写回的结果 | 数据前递或暂停 |
| Load-Use Hazard | Load 数据在 MEM 阶段结束后才产生 | 暂停与气泡插入 |
| Control Hazard | 分支或跳转改变程序执行路径 | PC 重定向、冲刷与分支预测 |

项目采用决策与执行相分离的设计。

```mermaid
flowchart TD

    A["PipelineState<br/>当前流水线状态"]
    B["Decoded Instruction<br/>译码结果"]

    H["HazardUnit::detect()"]

    A --> H
    B --> H

    H --> S["HazardSignals"]

    S --> F["Forward1E / Forward2E<br/>前递来源"]
    S --> ST["StallF / StallD<br/>暂停信号"]
    S --> FL["FlushD / FlushE<br/>冲刷信号"]

    F --> P["Pipeline::step()"]
    ST --> P
    FL --> P

    P --> N["写入新值 / 保持旧值 / 清空状态"]

    style H fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style S fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
    style P fill:#FEF3C7,stroke:#F59E0B,color:#92400E
    style N fill:#DCFCE7,stroke:#4ADE80,color:#166534
```

`HazardUnit` 只读取流水线状态并生成控制信号，不直接修改流水线数据。

`Pipeline::step()` 根据控制信号决定下一周期状态，从而实现正常推进、暂停保持和气泡插入。

### 02 · Data Forwarding

当后续指令依赖前面尚未写回的运算结果时，可以直接从流水线寄存器获取所需数据，而不必等待 WB 阶段完成。

```mermaid
flowchart LR

    REG["ID/EX<br/>寄存器操作数快照"]
    EM["EX/MEM<br/>较新的运算结果"]
    MW["MEM/WB<br/>较早的写回结果"]

    H["Hazard Unit"]
    MUX["Forwarding MUX"]
    ALU["ALU"]

    REG --> MUX
    EM -->|Priority 1| MUX
    MW -->|Priority 2| MUX

    H -.->|Forward1E / Forward2E| MUX

    MUX --> ALU

    style EM fill:#DCFCE7,stroke:#4ADE80,color:#166534
    style MW fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style MUX fill:#FEF3C7,stroke:#F59E0B,color:#92400E
    style H fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
```

项目支持两条主要前递路径：

| 前递路径 | 数据来源 | 优先级 |
| :--- | :--- | :---: |
| EX/MEM → EX | 较新的可用执行结果 | 1 |
| MEM/WB → EX | 较早的写回结果 | 2 |
| Register | ID 阶段读取的寄存器值 | 3 |

当多个生产者同时匹配同一个源寄存器时，必须优先考虑最新的生产者。

如果 EX/MEM 中最新的生产者是尚未取得访存结果的 Load 指令，则不能直接使用其地址计算结果，也不能退回 MEM/WB 获取更早的旧值，而应由暂停机制保证数据正确性。

### 03 · Load-Use Hazard

普通 ALU 运算的结果在 EX 阶段结束时即可获得，而 Load 指令的数据需要等到 MEM 阶段结束才能获得。

```assembly
lw  x1, 0(x0)
add x2, x1, x1
```

即使开启数据前递，紧随 Load 的消费者仍然需要暂停一个周期。

| Instruction | C1 | C2 | C3 | C4 | C5 | C6 | C7 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| lw x1,0(x0) | IF | ID | EX | MEM | WB | | |
| add x2,x1,x1 | | IF | ID | ID / Stall | EX | MEM | WB |
| Bubble | | | | EX | | | |

冒险检测需要同时满足以下条件：

- 生产者是 Load 指令。
- 消费者实际使用生产者的目的寄存器。
- 目的寄存器不是 x0。

检测到冒险后，产生三个控制信号：

| Signal | Value | Effect |
| :--- | :---: | :--- |
| StallF | 1 | 冻结 PC，暂停取指 |
| StallD | 1 | 保持 IF/ID 状态 |
| FlushE | 1 | 清空下一周期 ID/EX，插入气泡 |

当 Load 指令进入 WB 阶段后，其访存结果已经保存在 MEM/WB 中，此时通过 `MEM/WB → EX` 完成数据前递。

### 04 · Control Hazard & PC Redirect

条件分支与跳转指令可能改变程序执行路径，而流水线前端已经取出的指令可能属于错误路径。

项目根据指令类型选择不同的跳转解析阶段。

| 指令类型 | 解析阶段 | 目标地址计算 | 重定向时的最大冲刷范围 |
| :--- | :---: | :--- | :---: |
| JAL | ID | PC + imm | 1 条年轻指令 |
| JALR | EX | (rs1 + imm) & ~1 | 2 条年轻指令 |
| Conditional Branch | EX | PC + imm | 2 条年轻指令 |

实际冲刷条数取决于相关阶段中是否存在有效指令。

#### Next PC Priority

```mermaid
flowchart TD

    A["Next PC Selection"]

    A --> B{"EX 阶段需要重定向？"}
    B -->|Yes| B1["使用 EX 跳转目标<br/>撤销年轻指令的暂停并冲刷"]
    B -->|No| C{"存在数据冒险暂停？"}

    C -->|Yes| C1["保持当前 PC"]
    C -->|No| D{"ID 阶段存在 JAL？"}

    D -->|Yes| D1["使用 JAL 目标地址"]
    D -->|No| E{"IF 阶段预测目标有效？"}

    E -->|Yes| E1["使用预测目标地址"]
    E -->|No| F["PC + 4"]

    style B1 fill:#FEE2E2,stroke:#EF4444,color:#991B1B
    style C1 fill:#FEF3C7,stroke:#F59E0B,color:#92400E
    style D1 fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style E1 fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
    style F fill:#DCFCE7,stroke:#4ADE80,color:#166534
```

同一周期内可能存在多个 PC 更新请求。EX 阶段中的指令比 ID 和 IF 阶段的指令更早进入流水线，因此 EX 重定向具有最高优先级。

ID 阶段的 JAL 不应越过数据暂停，否则可能覆盖正在等待的有效指令。

---

## 🎯 动态分支预测 | Branch Prediction

### 01 · Prediction Strategies

项目实现三种条件分支预测策略。

| 特征 | Static Not Taken | One-Bit | Two-Bit |
| :--- | :---: | :---: | :---: |
| 预测依据 | 固定不跳转 | 最近一次结果 | 历史饱和计数 |
| 状态数量 | 1 | 2 | 4 |
| 初始倾向 | 不跳转 | 不跳转 | 弱不跳转 |
| 历史状态开销 | 无 | 1 bit | 2 bits |
| 动态更新 | No | Yes | Yes |

### 02 · BHT & BTB

动态预测由 BHT 和 BTB 两种结构共同完成。

| 结构 | 全称 | 主要作用 |
| :--- | :--- | :--- |
| BHT | Branch History Table | 保存分支方向的历史预测状态 |
| BTB | Branch Target Buffer | 保存分支目标地址 |

```mermaid
flowchart TD

    A["IF Stage<br/>PC + Instruction"]

    A --> B{"是否为条件分支？"}

    B -->|No| F["默认顺序取指<br/>PC + 4"]
    B -->|Yes| C["查询 BHT<br/>预测分支方向"]

    C --> D{"预测跳转？"}

    D -->|No| F
    D -->|Yes| E["查询 BTB"]

    E --> G{"BTB 命中？"}

    G -->|Yes| H["使用预测目标地址"]
    G -->|No| F

    H --> I["EX Stage<br/>确定真实下一 PC"]
    F --> I

    I --> J{"预测地址正确？"}

    J -->|Yes| K["继续执行"]
    J -->|No| L["重定向 PC<br/>冲刷错误路径"]

    K --> M["更新 BHT / BTB"]
    L --> M

    style C fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style E fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
    style K fill:#DCFCE7,stroke:#4ADE80,color:#166534
    style L fill:#FEE2E2,stroke:#EF4444,color:#991B1B
```

预测发生在 IF 阶段，实际分支结果在 EX 阶段确定。

当 BHT 预测跳转时，进一步查询 BTB 获取目标地址；若 BTB 未命中，则暂时按照顺序地址取指。

EX 阶段根据实际分支结果更新预测状态，必要时重定向 PC 并冲刷错误路径。

### 03 · One-Bit Predictor

一位预测器记录分支最近一次的执行结果。

```mermaid
stateDiagram-v2
    direction LR

    state "0 · Not Taken" as N
    state "1 · Taken" as T

    [*] --> N

    N --> T : Taken
    N --> N : Not Taken

    T --> T : Taken
    T --> N : Not Taken
```

一位预测器结构简单、更新迅速，但容易受到单次异常分支结果的影响。

### 04 · Two-Bit Saturating Counter

二位预测器通过四个状态记录分支的历史倾向，降低单次异常结果导致预测方向反复改变的可能性。

```mermaid
stateDiagram-v2
    direction LR

    state "00 · Strongly Not Taken" as S0
    state "01 · Weakly Not Taken" as S1
    state "10 · Weakly Taken" as S2
    state "11 · Strongly Taken" as S3

    [*] --> S1

    S0 --> S0 : Not Taken
    S0 --> S1 : Taken

    S1 --> S0 : Not Taken
    S1 --> S2 : Taken

    S2 --> S1 : Not Taken
    S2 --> S3 : Taken

    S3 --> S2 : Not Taken
    S3 --> S3 : Taken
```

| Counter | Prediction |
| :---: | :--- |
| 00 | 强不跳转 |
| 01 | 弱不跳转 |
| 10 | 弱跳转 |
| 11 | 强跳转 |

实际跳转时计数器饱和加一，实际不跳转时饱和减一。

计数器处于强预测状态时，单次反向结果只会将其转换为弱预测状态，而不会立即改变预测方向。

---

<a name="demonstration"></a>

## 🖥️ 运行演示 | Demonstration

### Demo 01 · Arithmetic, Forwarding & Memory Access

**数据前递、算术运算与访存演示**

<div align="center">

<img src="./screenshots/%E6%95%B0%E6%8D%AE%E5%89%8D%E9%80%92%E3%80%81%E8%BF%90%E7%AE%97%E3%80%81%E8%AE%BF%E5%AD%98%E6%BC%94%E7%A4%BA.png" alt="Arithmetic Forwarding and Memory Access" width="100%" />

<sub>Figure 2. 算术逻辑运算、数据前递与访存执行过程</sub>

</div>

通过流水线时序图、寄存器状态及事件日志，可以观察：

- 多条指令在五个流水线阶段中的重叠执行。
- ALU 算术逻辑运算与结果写回。
- RAW 数据依赖及前递来源。
- Load / Store 指令的数据存储器访问。
- 字节读取中的符号扩展与零扩展。

示例程序：

```assembly
addi x1, x0, 10
addi x2, x1, 20
add  x3, x1, x2

sw   x3, 0(x0)
lw   x4, 0(x0)
```

预期结果：

```text
x1 = 10
x2 = 30
x3 = 40
x4 = 40

Memory[0x00000000] = 40
```

---

### Demo 02 · Load-Use Hazard

**Load-Use 冒险、暂停与气泡插入演示**

<div align="center">

<img src="./screenshots/Load-Use%E5%86%92%E9%99%A9%E6%BC%94%E7%A4%BA.png" alt="Load-Use Hazard Demonstration" width="100%" />

<sub>Figure 3. Load-Use 冒险检测与流水线暂停处理</sub>

</div>

示例程序：

```assembly
addi x1, x0, 25
sw   x1, 0(x0)

lw   x2, 0(x0)
add  x3, x2, x2
```

当 LW 指令处于 EX 阶段时，ADD 指令已经进入 ID 阶段并依赖 x2。

模拟器检测到 Load-Use 冒险后，保持 PC 与 IF/ID 状态，清空下一周期 ID/EX，向 EX 阶段插入气泡。

暂停一个周期后，通过 MEM/WB 前递路径获取实际访存结果。

```text
Expected Result

x1 = 25
x2 = 25
x3 = 50

Load-Use Stall = 1
```

以上暂停次数针对开启数据前递的运行模式。

---

### Demo 03 · Jump & Control Hazard

**JAL、JALR 跳转与控制冒险演示**

<div align="center">

<img src="./screenshots/%E8%B7%B3%E8%BD%AC%E6%BC%94%E7%A4%BA.png" alt="Jump and Control Hazard Demonstration" width="100%" />

<sub>Figure 4. 跳转指令、PC 重定向与错误路径冲刷</sub>

</div>

示例程序：

```assembly
jal  x1, function

addi x2, x0, 20
jal  x0, end

function:
    addi x3, x0, 30
    jalr x0, 0(x1)

end:
    addi x4, x0, 40
```

通过运行该程序，可以观察 JAL 在 ID 阶段解析跳转目标，JALR 在 EX 阶段根据寄存器值计算返回地址，以及错误路径指令被冲刷的过程。

预期结果：

```text
x1 = 4
x2 = 20
x3 = 30
x4 = 40
```

---

<a name="benchmark"></a>

## 📊 综合测试与性能分析 | Performance Benchmark

### 01 · Four Execution Modes

为了量化不同流水线优化机制的实际收益，项目设计了四种运行模式。

在保持测试程序、处理器结构及初始状态一致的前提下，仅改变数据前递开关与分支预测算法。

| Execution Mode | Data Forwarding | Branch Prediction |
| :--- | :---: | :--- |
| Baseline | OFF | Static Not Taken |
| Forwarding | ON | Static Not Taken |
| 1-bit Predictor | ON | One-Bit Dynamic |
| 2-bit Predictor | ON | Two-Bit Dynamic |

```mermaid
flowchart LR

    A["Baseline<br/>基础流水线"]
    B["Forwarding<br/>数据前递"]
    C["1-bit Predictor<br/>一位动态预测"]
    D["2-bit Predictor<br/>二位动态预测"]

    A -->|减少数据暂停| B
    B -->|减少错误取指| C
    C -->|增强历史稳定性| D

    style A fill:#F1F5F9,stroke:#94A3B8,color:#334155
    style B fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style C fill:#EDE7F6,stroke:#A78BFA,color:#5B21B6
    style D fill:#DCFCE7,stroke:#4ADE80,color:#166534
```

### 02 · Performance Metrics

| 指标 | 含义 |
| :--- | :--- |
| Cycles | 程序执行的总周期数 |
| Retired Instructions | 已完成的有效指令数量 |
| CPI | 平均每条指令所需周期数 |
| IPC | 平均每周期完成的指令数量 |
| Stall Cycles | 流水线暂停周期数 |
| Forwarding Count | 发生前递的操作数数量 |
| Flush Count | 流水线冲刷事件次数 |
| Flushed Instructions | 被作废的有效指令数量 |
| Prediction Accuracy | 条件分支下一 PC 预测准确率 |
| Speedup | 相对于基准模式的周期加速比 |

主要性能指标的计算方式：

```text
CPI      = Cycles / Retired Instructions

IPC      = Retired Instructions / Cycles

Accuracy = Correct Predictions / Conditional Branches × 100%

Speedup  = Baseline Cycles / Optimized Cycles
```

### 03 · Benchmark A — Loop & Memory Access

该测试程序的循环体包含 SW、LW、ADD、ADDI 和 BNE 指令，能够同时产生数据依赖、Load-Use 冒险以及重复出现的条件分支。

每轮循环中的 Load-Use 冒险和分支预测开销会不断累积，因此适合用于比较不同优化机制的效果。

#### Experimental Results

| Metric | Baseline | Forwarding | 1-bit | 2-bit |
| :--- | ---: | ---: | ---: | ---: |
| Cycles | 228 | 166 | **132** | **132** |
| Retired | 104 | 104 | 104 | 104 |
| CPI | 2.192 | 1.596 | **1.269** | **1.269** |
| IPC | 0.456 | 0.627 | **0.788** | **0.788** |
| Stall Cycles | 82 | 20 | 20 | 20 |
| Prediction Accuracy | 5.00% | 5.00% | **90.00%** | **90.00%** |
| Speedup | 1.000× | 1.373× | **1.727×** | **1.727×** |
| Result Consistency | PASS | PASS | PASS | PASS |

#### Execution Cycles

```text
Lower is Better

Baseline       ████████████████████████████████████████  228
Forwarding     █████████████████████████████              166
1-bit          ███████████████████████                    132
2-bit          ███████████████████████                    132
```

#### Stall Cycles

```text
Lower is Better

Baseline       ████████████████████████████████████████   82
Forwarding     ██████████                                 20
1-bit          ██████████                                 20
2-bit          ██████████                                 20
```

#### Branch Prediction Accuracy

```text
Higher is Better

Baseline       ██                                         5%
Forwarding     ██                                         5%
1-bit          ████████████████████████████████████      90%
2-bit          ████████████████████████████████████      90%
```

<div align="center">

<table>
<tr>
<td align="center" width="25%">
<h2>42.11%</h2>
总周期降幅
</td>
<td align="center" width="25%">
<h2>75.61%</h2>
暂停周期降幅
</td>
<td align="center" width="25%">
<h2>90%</h2>
动态预测准确率
</td>
<td align="center" width="25%">
<h2>1.727×</h2>
综合加速比
</td>
</tr>
</table>

</div>

#### Results Analysis

**Baseline → Forwarding**

启用数据前递后，普通 RAW 数据依赖不再需要等待结果写回寄存器。

暂停周期从 82 降低至 20，减少 62 个周期，总执行周期从 228 降低至 166。

**Forwarding → Dynamic Prediction**

动态分支预测能够根据历史分支结果提前选择下一条指令地址，减少错误取指与流水线冲刷。

预测准确率从 5% 提升至 90%，执行周期进一步从 166 降低至 132。

**One-Bit → Two-Bit**

在该循环测试中，两种动态预测器均达到 90% 的预测准确率，执行周期均为 132。

由于循环分支方向具有较强的规律性，二位预测器的抗抖动特性没有带来额外收益。

---

### 04 · Benchmark B — Comprehensive Instruction Test

除循环访存测试外，项目还使用综合汇编程序验证基础运算、访存、数据冒险、Load-Use、控制冒险、JAL/JALR 及循环分支等功能。

| Metric | Baseline | Forwarding | 1-bit | 2-bit |
| :--- | ---: | ---: | ---: | ---: |
| Cycles | 130 | 96 | **82** | **82** |
| Retired | 67 | 67 | 67 | 67 |
| CPI | 1.940 | 1.433 | **1.224** | **1.224** |
| IPC | 0.515 | 0.698 | **0.817** | **0.817** |
| Stall Cycles | 35 | 1 | 1 | 1 |
| Forwarding Count | 0 | 20 | 28 | 28 |
| Prediction Accuracy | 9.09% | 9.09% | **72.73%** | **72.73%** |
| Speedup | 1.000× | 1.354× | **1.585×** | **1.585×** |

```text
Execution Cycles · Lower is Better

Baseline       ██████████████████████████  130
Forwarding     ███████████████████          96
1-bit          ████████████████             82
2-bit          ████████████████             82
```

综合测试中，动态预测模式相对于 Baseline 模式减少了约 36.92% 的执行周期。

各模式在改变执行效率的同时，保持最终寄存器与数据存储器结果一致。

---

### 05 · Why Isn't Two-Bit Always Faster?

> 更复杂的分支预测算法，为什么不一定带来更好的性能？

在实际测试中，一位与二位预测器可能具有完全相同的预测准确率与执行周期数。

二位预测器的主要优势在于保持历史预测状态的稳定性，尤其适用于分支方向偶尔发生变化、随后又恢复原有规律的场景。

对于具有稳定跳转规律的简单循环，两种预测器在经过初始学习后都可能保持正确预测。循环退出后，如果同一分支地址不再被访问，二位预测器也就没有机会体现其状态保持优势。

因此，预测算法的实际收益取决于：

- 同一分支地址的重复访问次数。
- 分支方向变化的频率与规律。
- 预测器的初始状态。
- BHT 与 BTB 的命中情况。

### 06 · Benchmark C — Nested Loop

为了进一步观察二位预测器在反复进入循环场景中的表现，联合测试报告还记录了嵌套循环测试。

| Metric | Baseline | Forwarding | 1-bit | 2-bit |
| :--- | ---: | ---: | ---: | ---: |
| Cycles | 158 | 112 | 84 | **82** |
| Retired | 70 | 70 | 70 | 70 |
| CPI | 2.257 | 1.600 | 1.200 | **1.171** |
| Prediction Accuracy | 13.64% | 13.64% | 72.73% | **77.27%** |
| Speedup | 1.000× | 1.411× | 1.881× | **1.927×** |

在该嵌套循环场景中，二位预测器相比一位预测器进一步减少了误预测开销。

这说明不同预测算法的性能差异需要结合具体程序的分支行为进行分析，而不能仅根据算法复杂程度判断。

### Performance Summary

| 测试场景 | 基准周期 | 最优周期 | 周期降幅 | 最优加速比 |
| :--- | ---: | ---: | ---: | ---: |
| 循环访存测试 | 228 | 132 | 42.11% | 1.727× |
| 综合指令测试 | 130 | 82 | 36.92% | 1.585× |
| 嵌套循环测试 | 158 | 82 | 48.10% | 1.927× |

> 优化的收益取决于程序的行为特征，而非算法本身的复杂程度。

以上加速比均根据模拟执行周期数计算，假设不同运行模式的时钟周期长度相同，不代表宿主机实际运行时间的加速比。

详细测试数据与验证过程见 [联合测试报告](tests/test_report.md)。

---

<a name="structure"></a>

## 📂 工程目录 | Project Structure

```text
RISC-V_Pipeline_Simulator/
│
├── CMakeLists.txt
├── README.md
│
├── config/
│   └── config.h
│
├── include/
│   ├── assembler.h
│   ├── instruction.h
│   ├── cpu.h
│   ├── pipeline.h
│   ├── registers.h
│   ├── memory.h
│   ├── alu.h
│   ├── control_unit.h
│   ├── hazard_unit.h
│   ├── branch_predictor.h
│   └── statistics.h
│
├── src/
│   ├── main.cpp
│   ├── assembler.cpp
│   ├── instruction.cpp
│   ├── cpu.cpp
│   ├── pipeline.cpp
│   ├── registers.cpp
│   ├── memory.cpp
│   ├── alu.cpp
│   ├── control_unit.cpp
│   ├── hazard_unit.cpp
│   ├── branch_predictor.cpp
│   └── statistics.cpp
│
├── gui/
│   ├── mainwindow.h
│   ├── mainwindow.cpp
│   ├── mainwindow.ui
│   ├── pipeline_widget.h
│   └── pipeline_widget.cpp
│
├── tests/
│   ├── test_programs.asm
│   ├── test_simulator.cpp
│   └── test_report.md
│
└── screenshots/
    ├── 软件主界面.png
    ├── 数据前递、运算、访存演示.png
    ├── Load-Use冒险演示.png
    └── 跳转演示.png
```

| Directory | Description |
| :--- | :--- |
| [`include/`](include/) | 类定义、公共数据结构及模块接口 |
| [`src/`](src/) | 模拟器核心逻辑与功能实现 |
| [`gui/`](gui/) | Qt 主窗口及流水线动态可视化 |
| [`config/`](config/) | 处理器参数与运行模式配置 |
| [`tests/`](tests/) | 汇编测试程序、功能验证与性能测试 |
| [`screenshots/`](screenshots/) | 软件运行界面及功能演示 |
| [`CMakeLists.txt`](CMakeLists.txt) | CMake 工程构建与 Qt 库链接 |

---

## 🛠️ 技术栈 | Technology Stack

<div align="center">

<img src="https://skillicons.dev/icons?i=cpp,qt,cmake,git,github,vscode&theme=dark" />

</div>

| Technology | Purpose |
| :--- | :--- |
| C++17 | 核心模拟器与模块化开发 |
| RISC-V RV32I | 指令编码与处理器执行模型 |
| Qt 6.8.3 | 图形化交互界面 |
| Qt Widgets | 窗口组件与用户交互 |
| Qt Designer | 主窗口布局设计 |
| QPainter | 流水线时序图及性能可视化 |
| CMake | 工程配置与构建管理 |
| MinGW | C++ 编译工具链 |
| Git & GitHub | 版本控制与协同开发 |

---

<a name="quick-start"></a>

## 🚀 快速开始 | Quick Start

### Development Environment

以下为项目开发与演示使用的环境。

| Environment | Version |
| :--- | :--- |
| Operating System | Windows |
| C++ Standard | C++17 |
| Qt | 6.8.3 |
| Compiler | MinGW 13.1.0 64-bit |
| Build System | CMake |
| IDE | Qt Creator |

### Step 1 · Clone the Repository

```bash
git clone https://github.com/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator.git

cd RISC-V_Pipeline_Simulator
```

### Step 2 · Build with Qt Creator

1. 安装 Qt 6.8.3 与对应的 MinGW 编译工具链。
2. 启动 Qt Creator。
3. 打开项目根目录下的 `CMakeLists.txt`。
4. 选择 `Desktop Qt 6.8.3 MinGW 64-bit` Kit。
5. 完成 CMake 工程配置。
6. 选择 `riscv_simulator` 运行目标。
7. 构建并运行项目。

### Step 3 · Start Simulation

```mermaid
flowchart LR

    A["输入汇编代码"]
    B["汇编装载"]
    C["选择运行模式"]
    D["单周期执行<br/>连续运行"]
    E["观察执行状态"]
    F["性能对比"]

    A --> B --> C --> D --> E --> F

    style A fill:#DBEAFE,stroke:#60A5FA,color:#1E40AF
    style D fill:#FEF3C7,stroke:#F59E0B,color:#92400E
    style F fill:#DCFCE7,stroke:#4ADE80,color:#166534
```

用户可以自行输入汇编程序，也可以加载项目提供的测试示例。

---

## 💻 Hello, RISC-V!

### Your First Assembly Program

在汇编编辑器中输入：

```assembly
addi x1, x0, 10
addi x2, x0, 20
add  x3, x1, x2
```

对应机器码：

| PC | Assembly | Machine Code |
| :--- | :--- | :--- |
| 0x00000000 | addi x1,x0,10 | 0x00A00093 |
| 0x00000004 | addi x2,x0,20 | 0x01400113 |
| 0x00000008 | add x3,x1,x2 | 0x002081B3 |

开启数据前递后的流水线执行过程：

| Instruction | C1 | C2 | C3 | C4 | C5 | C6 | C7 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| addi x1,x0,10 | IF | ID | EX | MEM | WB | | |
| addi x2,x0,20 | | IF | ID | EX | MEM | WB | |
| add x3,x1,x2 | | | IF | ID | EX | MEM | WB |

预期执行结果：

```text
Registers
────────────────────
x1 = 10
x2 = 20
x3 = 30

Performance
────────────────────
Cycles  = 7
Retired = 3
CPI     = 2.333
IPC     = 0.429
```

在第 5 个周期，ADD 指令进入 EX 阶段，通过 MEM/WB 和 EX/MEM 两条前递路径分别获取 x1 与 x2 的值。

---

## 🧪 测试与验证 | Testing

项目通过模块功能测试、综合汇编程序及多运行模式对照实验验证模拟器的正确性。

### Test Coverage

- [x] 汇编指令编码与译码
- [x] 六种基本指令格式
- [x] 算术逻辑运算
- [x] 立即数处理
- [x] 存储器读写与符号扩展
- [x] x0 寄存器恒零验证
- [x] 基础流水线周期验证
- [x] RAW 数据冒险检测
- [x] 数据前递优先级
- [x] Load-Use 冒险处理
- [x] 流水线暂停与气泡插入
- [x] 错误路径指令冲刷
- [x] JAL 与 JALR 跳转
- [x] 一位与二位分支预测
- [x] BHT 与 BTB 状态验证
- [x] 四种运行模式结果一致性

### Independent Core Testing

模拟器核心逻辑与 Qt 图形界面解耦，可以不依赖 Qt 独立编译核心测试程序。

```bash
g++ -std=c++17 -O2 -Iconfig -Iinclude -UNDEBUG \
    src/alu.cpp src/assembler.cpp \
    src/branch_predictor.cpp src/control_unit.cpp \
    src/cpu.cpp src/hazard_unit.cpp \
    src/instruction.cpp src/memory.cpp \
    src/pipeline.cpp src/registers.cpp \
    src/statistics.cpp tests/test_simulator.cpp \
    -o test_simulator
```

运行测试：

```bash
./test_simulator
```

测试资源：

- [汇编测试程序](tests/test_programs.asm)
- [综合测试源代码](tests/test_simulator.cpp)
- [联合测试报告](tests/test_report.md)

---

<a name="contributors"></a>

## 👥 贡献者 | Contributors

<div align="center">

<table>
<tr>
<td align="center" width="50%">

<a href="https://github.com/WanNanzhuo-Guoguo">
<img src="https://github.com/WanNanzhuo-Guoguo.png?size=200" width="120" alt="WanNanzhuo-Guoguo"/>
<br />
<strong>WanNanzhuo-Guoguo</strong>
</a>

<br /><br />

<strong>Core Architecture & Integration</strong>

<br />

处理器核心与系统集成

<br /><br />

<a href="https://github.com/WanNanzhuo-Guoguo">
<img src="https://img.shields.io/badge/GitHub-Profile-181717?style=for-the-badge&logo=github&logoColor=white" />
</a>

</td>

<td align="center" width="50%">

<a href="https://github.com/ro111Doc">
<img src="https://github.com/ro111Doc.png?size=200" width="120" alt="ro111Doc"/>
<br />
<strong>ro111Doc</strong>
</a>

<br /><br />

<strong>Pipeline Optimization & Visualization</strong>

<br />

流水线优化与动态可视化

<br /><br />

<a href="https://github.com/ro111Doc">
<img src="https://img.shields.io/badge/GitHub-Profile-181717?style=for-the-badge&logo=github&logoColor=white" />
</a>

</td>
</tr>
</table>

</div>

### Development Responsibilities

<table>
<tr>
<th width="50%">

<a href="https://github.com/WanNanzhuo-Guoguo">
@WanNanzhuo-Guoguo
</a>

</th>
<th width="50%">

<a href="https://github.com/ro111Doc">
@ro111Doc
</a>

</th>
</tr>
<tr>
<td valign="top">

**Core Architecture**

- 项目总体架构设计
- 公共模块接口设计
- 汇编器与指令编码
- 指令译码与反汇编
- ALU 与控制单元
- 寄存器与存储器
- 五级流水线寄存器
- 流水线周期调度
- CPU 统一管理
- Qt 主窗口设计
- CMake 工程构建
- 系统集成与基础验证

</td>
<td valign="top">

**Pipeline Optimization**

- 流水线冒险检测
- 数据前递机制
- Load-Use 冒险处理
- 流水线暂停与冲刷
- 控制冒险处理机制
- 一位动态分支预测
- 二位动态分支预测
- BHT 与 BTB 实现
- 性能统计模块
- 流水线动态可视化
- 四模式性能对比
- 综合测试与结果分析

</td>
</tr>
</table>

双方共同完成模块接口设计、系统联调、综合功能验证及项目文档整理。

---

## 📌 项目总结与未来拓展 | Roadmap

本项目从经典 RISC-V 五级流水线出发，完成了从汇编指令处理、处理器核心执行到流水线冒险处理、动态分支预测和性能可视化的完整模拟过程。

项目不仅验证了流水线的基本运行机制，也通过实际对照实验量化了数据前递与动态分支预测带来的性能收益。

### Development Progress

| Module | Status |
| :--- | :---: |
| Assembler & Decoder | ✅ Completed |
| RV32I Instruction Subset | ✅ Completed |
| Five-Stage Pipeline | ✅ Completed |
| Current / Next Scheduling | ✅ Completed |
| Hazard Detection | ✅ Completed |
| Data Forwarding | ✅ Completed |
| Stall & Flush | ✅ Completed |
| Dynamic Branch Prediction | ✅ Completed |
| Qt Visualization | ✅ Completed |
| Performance Benchmark | ✅ Completed |
| System Integration | ✅ Completed |

### Future Work

当前项目定位于教学型流水线模拟器，并非完整的商用 RISC-V 处理器实现。

未来可以进一步探索：

- [ ] 更完整的 RISC-V 指令集支持
- [ ] Cache 与多级存储体系模拟
- [ ] 更复杂的动态分支预测算法
- [ ] 多周期功能部件与执行延迟
- [ ] 乱序执行与动态指令调度
- [ ] 更丰富的处理器内部数据通路可视化
- [ ] 跨平台构建与应用程序发布

---

<div align="center">

## ⭐ Star This Repository

如果本项目对你的计算机体系结构学习、RISC-V 指令理解或流水线设计有所帮助，欢迎点亮 Star！

<a href="https://github.com/WanNanzhuo-Guoguo/RISC-V_Pipeline_Simulator">
<img src="https://img.shields.io/badge/Give%20Us%20a-Star-FFD700?style=for-the-badge&logo=github&logoColor=black" />
</a>

<br /><br />

**Built with C++ · Powered by Qt · Inspired by RISC-V**

*Every instruction has a journey.*

Made with ❤️ by

<a href="https://github.com/WanNanzhuo-Guoguo">WanNanzhuo-Guoguo</a>
&
<a href="https://github.com/ro111Doc">ro111Doc</a>

<br /><br />

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:00599C,50:283272,100:41CD52&height=120&section=footer" width="100%" />

</div>