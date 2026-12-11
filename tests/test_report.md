# RISC-V 五级流水线模拟器 联合测试报告

成员 B · 第六阶段：联合测试与综合性能实验

被测工程：`riscv-pipeline-simulator`（CMake + Qt6 版本）

本阶段只新增测试代码，`src/`、`include/`、`config/`、`CMakeLists.txt` 未作任何修改。报告中的全部数据均来自实际编译、实际运行，未做人工修饰。

---

## 一、测试环境与入口

| 项目 | 内容 |
|---|---|
| 工程形态 | CMake 工程，`riscv_core` 静态库 + `riscv_simulator`（Qt6 Widgets）GUI |
| 工程目标工具链 | Qt 6.8.3 MinGW 64-bit，`D:/QT/Tools/mingw1310_64/bin/g++.exe` |
| 本次验证工具链 | g++ (Ubuntu 11.4.0) 11.4.0，`-std=c++17 -O2 -UNDEBUG`，Linux x86-64 |
| 测试入口 | `tests/test_simulator.cpp` + `tests/test_programs.asm` |
| 断言总数 | 202 项，全部通过 |

`CMakeLists.txt` 的 `BUILD_TESTING` 段已经写好了 `foreach(test_name hazard_unit branch_predictor statistics cpu simulator)`，也就是说 `tests/test_simulator.cpp` 会被自动编译成 `test_simulator` 并注册为 CTest 用例 `simulator`，工作目录设为工程根目录。因此这两个测试文件覆盖进去即可，构建脚本一行不用改。

在 Qt Creator 里直接跑：

```
构建 → 运行 CTest（或终端 ctest --output-on-failure）
```

命令行单独编译（不依赖 Qt）：

```bash
g++ -std=c++17 -O2 -Iconfig -Iinclude -UNDEBUG \
    src/alu.cpp src/assembler.cpp src/branch_predictor.cpp src/control_unit.cpp \
    src/cpu.cpp src/hazard_unit.cpp src/instruction.cpp src/memory.cpp \
    src/pipeline.cpp src/registers.cpp src/statistics.cpp \
    tests/test_simulator.cpp -o test_simulator

./test_simulator          # 全量断言，202 项
./test_simulator --bench  # 四模式性能对比表
./test_simulator --demo   # PPT 演示程序运行数据
```

---

## 二、与成员 A 的集成情况

本次拿到的工程里 `src/pipeline.cpp` 已由 A 完成接线（约 1000 行），按第十四节顺序调用 `hazardUnit.detect()`、`predictor.predict/update()`、`hazardUnit.applyRedirect()`，并正确填写 `CycleRecord` 的 `forwardedOperands`、`flushedInstructions`、`branchResolved` 等字段；`statistics.cpp` 的 `predictionAccuracy()` 也已按 10.7 的约定返回 0～100 的百分数。集成侧不再需要改动任何源文件。

集成验证做了三件事：

1. **保留 A 原有的整机验收程序**。工程里原有的 `tests/test_programs.asm` 是一段 66 行、覆盖 Part1～Part8 的综合程序，原来的 `test_simulator.cpp` 用一张 32 个寄存器的期望表在四种模式下校验它。这段程序已原样并入新用例集的 `I01_ACCEPTANCE`，期望表、`branchCount=11`、`retiredInstructions=67` 全部保留，因此 A 的验收覆盖没有丢失，只是从"唯一的测试"变成了"回归集里的第一条"。
2. **逐周期核对统计口径**。`CycleRecord` 的五个 `stages` 状态、`forwardedOperands`、`flushedInstructions`、`branchResolved` 都与 GUI 显示取同一份数据，测试里直接用这些字段断言，避免"测试通过但界面显示不对"。
3. **两处接口行为差异在测试侧适配，不改源码**：
   - `setFault()` 会同时把 `finished` 置为 true（异常即停止）。因此异常用例断言的是 `faulted == true` 且错误信息内容正确，而不是"faulted 且未 finished"。
   - `predictionAccuracy()` 返回百分数，`--bench` 表头直接标注 `(%)`，不再乘 100。

---

## 三、测试框架

`tests/test_simulator.cpp` 只用 C++17 标准库，不引入第三方框架。

- 用例集写在 `tests/test_programs.asm` 里，用 `# ===== TEST: NAME =====` 与 `# ===== END TEST =====` 包围；演示程序用 `# ===== DEMO: NAME =====` 包围。
- 每个用例**单独汇编、单独运行**，互不干扰；用例可指定运行模式与初始化回调（如 T08 先写 `Memory[0]=15`）。
- 断言覆盖寄存器、内存、周期数、完成指令数、CPI/IPC、停顿数、前递数、冲刷数与冲刷指令数、分支统计、BHT/BTB 表项、异常状态。
- 用例文件路径按 `tests/test_programs.asm`、`../tests/test_programs.asm`、`./test_programs.asm` 依次回退，从工程根目录或 `tests/` 目录启动都能找到。
- 末尾输出 `Passed / Failed` 计数，失败时返回非零退出码，可被 CTest 正确判为失败。

用例清单共 18 个 asm 用例：`I01_ACCEPTANCE`、`T01`～`T12`、`T16`、`E01`、`E02`、`E08`、`E09`。T13（动态预测）、T14（四模式对比）、T15（异常）不需要独立汇编程序，直接在 C++ 里复用 T12 程序或构造机器码，因此没有独立 asm 块。

---

## 四、必需测试 T01–T16

| 编号 | 用例 | 关键检查点 | 实测 | 结论 |
|---|---|---|---|---|
| I01 | `I01_ACCEPTANCE` | A 的整机验收程序，四模式 | 32 个寄存器与 4 个内存字全部符合期望；四模式 branchCount=11、retired=67；周期 130/96/82/82 | 通过 |
| T01 | `T01_ARITH` | add/sub/and/or/xor/sll/srl/sra/slt/sltu | x3=32 x4=18 x5=1 x6=31 x7=30 x8=56 x10=7 x12=0xFFFFFFFF x13=1 x14=0 | 通过 |
| T02 | `T02_IMM` | 立即数符号扩展、lui、移位立即数 | x1=0xFFFFFFFF x2=2047 x3=0xFFFFF800 x5=0 x6=0xFFFFFFFF x10=0xFFFFFF80 x11=0x0FFFFFFF x12=0x12345000 | 通过 |
| T03 | `T03_MEMORY` | sw/lw/sb/lb/lbu/sh/lh/lhu，小端序 | x3=0x12345678 x4=0x78 x6=0x12 x7=0x5678 x10=0xAABBCC00 x11=0x0000CC00 Memory[0x100]=0x12345678 | 通过 |
| T04 | `T04_X0` | x0 写入无效 | x0=0 x1=0 x2=5 x3=0 Memory[0]=0 | 通过 |
| T05 | `T05_NO_HAZARD` | 独立指令的周期数 | cycles=9 retired=5 stall=0 flush=0 | 通过 |
| T06 | `T06_RAW_FORWARDING` | 前递模式与基准模式对照 | 7 周期 0 停顿 4 前递 / 11 周期 4 停顿 | 通过 |
| T07 | `T07_FORWARD_PRIORITY` | EX/MEM 优先于 MEM/WB | x1=30 x2=60（若取旧值得到 20） | 通过 |
| T08 | `T08_LOAD_USE` | Load-use 停顿一周期 | cycles=7 stall=1 loadUseStalls=1 flush=0 | 通过 |
| T09 | `T09_STORE_FORWARDING` | Store 的 rs2 前递 | Memory[0]=42 stall=0 | 通过 |
| T10 | `T10_BRANCH_FLUSH` | 错误路径无副作用 | x3=0 x4=20 Memory[0]=0 flush=1 flushed=2 branch=1 | 通过 |
| T11 | `T11_JUMP` | JAL 链接、JALR 返回 | x1=4 x2=99 x3=7 x4=20 x5=5 | 通过 |
| T12 | `T12_LOOP_SUM` | 循环累加与统计口径 | x3=55 Memory[0]=55 retired=34 branch=10 | 通过 |
| T13 | 动态预测（复用 T12） | BHT 训练、计数器终值、BTB 目标 | 一位：方向正确 8 次失败 2 次；二位 counter=2；BTB tag=20 target=12 | 通过 |
| T14 | 四模式对比（复用 T12） | 结果一致性与单调性 | 78/56/42/42；寄存器与内存完全一致；CPI、IPC 公式自洽 | 通过 |
| T15 | 非法指令与非对齐访存 | 异常上报 | 非法指令 `Invalid instruction in ID stage`；非对齐 `Misaligned memory access`；异常后寄存器不被污染，非对齐 Load 不写回 | 通过 |
| T16 | `T16_DRAIN` | 流水线排空 | 6 条指令 cycles=10 retired=6 x6=6，周期记录数等于周期数 | 通过 |

---

## 五、额外重点测试 E01–E09

| 编号 | 检查内容 | 实测 | 结论 |
|---|---|---|---|
| E01 | 不使用 rs2 的指令不产生伪冒险（`addi x3,x1,2047` 的立即数 bit24..20 恰为 15，与 x15 同名） | 基准模式 stall=0，x3=2047 | 通过 |
| E02 | x0 不作为前递来源 | x2=0，前递次数=0 | 通过 |
| E03 | 无效指令不触发前递或停顿 | 直接构造 `PipelineState`，停顿与冲刷信号全 0 | 通过 |
| E04 | 更新的 Load 不被更旧的 MEM/WB 覆盖 | Forward1E 既不是 EX/MEM 也不是 MEM/WB | 通过 |
| E05 | BHT 索引冲突时检查 Tag | pc=0 与 pc=256 同索引，冲突地址使用初始状态 | 通过 |
| E06 | 计数器饱和 | 连续 8 次跳转封顶 3，连续 8 次不跳转见底 0 | 通过 |
| E07 | EX 重定向优先于年轻指令停顿 | StallF/StallD 被清除，FlushD/FlushE 置位，controlHazard=true | 通过 |
| E08 | JAL 的 PC+4 前递 | x1=4，x2=4 | 通过 |
| E09 | 嵌套循环（内层 10 次 × 外层 2 次） | x3=110；二位预测 82 周期、5 次冲刷，一位 84 周期、6 次冲刷 | 通过 |

合计 **202 项断言，通过 202 项，失败 0 项**。工程里原有的 `test_cpu`、`test_hazard_unit`、`test_branch_predictor`、`test_statistics` 四个单元测试在本次集成版本上同样全部通过。

---

## 六、综合性能实验

数据由 `./test_simulator --bench` 直接输出，全部为真实运行结果。

### 6.1 整机验收程序 `I01_ACCEPTANCE`

| 模式 | cycles | retired | CPI | IPC | stall | fwd | flush | 预测准确率 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Baseline | 130 | 67 | 1.940 | 0.515 | 35 | 0 | 13 | 9.09% |
| Forwarding | 96 | 67 | 1.433 | 0.698 | 1 | 20 | 13 | 9.09% |
| OneBit | 82 | 67 | 1.224 | 0.817 | 1 | 28 | 6 | 72.73% |
| TwoBit | 82 | 67 | 1.224 | 0.817 | 1 | 28 | 6 | 72.73% |

这是 A 的验收程序在四种模式下的真实表现：前递把 35 个数据停顿压到 1 个，动态预测把冲刷次数从 13 降到 6、预测准确率从 9.09% 提到 72.73%，周期数从 130 降到 82，加速比 1.59。

### 6.2 基础 RAW 冒险 `T06_RAW_FORWARDING`

| 模式 | cycles | retired | CPI | IPC | stall | fwd | flush | 预测准确率 | speedup |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Baseline | 11 | 3 | 3.667 | 0.273 | 4 | 0 | 0 | — | 1.000 |
| Forwarding | 7 | 3 | 2.333 | 0.429 | 0 | 4 | 0 | — | 1.571 |
| OneBit | 7 | 3 | 2.333 | 0.429 | 0 | 4 | 0 | — | 1.571 |
| TwoBit | 7 | 3 | 2.333 | 0.429 | 0 | 4 | 0 | — | 1.571 |

三指令程序在基准模式下 4 个停顿、11 周期，开启前递后停顿清零、7 周期，与任务书"关闭前递 11 周期、开启前递 7 周期"完全吻合。

### 6.3 控制冒险 `T10_BRANCH_FLUSH`

| 模式 | cycles | retired | CPI | IPC | stall | fwd | flush | 预测准确率 | speedup |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Baseline | 12 | 4 | 3.000 | 0.333 | 2 | 0 | 1 | 0% | 1.000 |
| Forwarding | 10 | 4 | 2.500 | 0.400 | 0 | 2 | 1 | 0% | 1.200 |
| OneBit | 10 | 4 | 2.500 | 0.400 | 0 | 2 | 1 | 0% | 1.200 |
| TwoBit | 10 | 4 | 2.500 | 0.400 | 0 | 2 | 1 | 0% | 1.200 |

该程序只有一次分支且实际跳转，静态不跳转必然失败；动态预测器第一次也按初始状态判为不跳转，因此四种模式都是 1 次误预测、冲刷 2 条指令。这正是"预测器冷启动"的代价，适合放在 PPT 里作为学习过程的起点。

### 6.4 循环累加 `T12_LOOP_SUM`

| 模式 | cycles | retired | CPI | IPC | stall | fwd | flush | 预测准确率 | speedup |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Baseline | 78 | 34 | 2.294 | 0.436 | 22 | 0 | 9 | 10.00% | 1.000 |
| Forwarding | 56 | 34 | 1.647 | 0.607 | 0 | 11 | 9 | 10.00% | 1.393 |
| OneBit | 42 | 34 | 1.235 | 0.810 | 0 | 19 | 2 | 80.00% | 1.857 |
| TwoBit | 42 | 34 | 1.235 | 0.810 | 0 | 19 | 2 | 80.00% | 1.857 |

三层递进很清楚：前递消掉 22 个数据停顿，动态预测把冲刷次数从 9 降到 2（首次冷启动 + 最后一次退出循环），预测准确率从 10% 升到 80%，IPC 从 0.436 提到 0.810。

一位与二位在这里相同，因为只有"9 次跳转 + 1 次不跳转"的单一模式，二位计数器饱和后与一位行为一致。这与任务书"简单循环不一定体现二位优于一位"的提醒吻合，所以补做了 6.5。

### 6.5 嵌套循环 `E09_NESTED_LOOP`

| 模式 | cycles | retired | CPI | IPC | stall | fwd | flush | 预测准确率 | speedup |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Baseline | 158 | 70 | 2.257 | 0.443 | 46 | 0 | 19 | 13.64% | 1.000 |
| Forwarding | 112 | 70 | 1.600 | 0.625 | 0 | 24 | 19 | 13.64% | 1.411 |
| OneBit | 84 | 70 | 1.200 | 0.833 | 0 | 40 | 6 | 72.73% | 1.881 |
| TwoBit | 82 | 70 | 1.171 | 0.854 | 0 | 41 | 5 | 77.27% | 1.927 |

内层循环反复进入，一位预测在每次重新进入时的首个分支上都会判错；二位计数器退出循环时只退到"弱跳转"，下次进入仍预测跳转，因此多正确一次、少一次冲刷、少 2 个周期。这是本项目最能说明二位饱和计数器价值的实验。

### 6.6 一致性结论

四种模式在同一程序上 32 个寄存器与数据内存完全一致（`I01`、`T14` 双重校验）。优化只改变耗时，不改变程序语义，符合"关闭前递不得改变执行结果"的约定。

---

## 七、遗留问题

1. **GUI 未纳入自动化测试。** `PipelineWidget` 的五个区域与事件列表靠人工观察验证，`updateHistory()` 目前是整表重绘，未做增量更新。汇报时应说明"核心逻辑自动化、GUI 人工验证"。
2. **异常处理为简化机制。** 非法指令、非对齐访存、超出 `maxCycles` 都会置 `faulted` 并停止，没有精确异常与流水线恢复，符合任务书"简化错误处理"的约定。
3. **`test_simulator.cpp` 的用例解析依赖注释标记。** 若后续有人改动 `# ===== TEST: ... =====` 的格式，需要同步改解析函数；这一点在文件头注释里已写明。

---

## 八、PPT 演示程序

`./test_simulator --demo` 的真实输出：

| 编号 | 程序 | 演示目的 | 周期（Base→Fwd→1Bit→2Bit） | 终值 |
|---|---|---|---|---|
| D1 | `D1_RAW` | 数据前递 | 11 → 7 → 7 → 7 | x1=10 x2=20 x3=10 |
| D2 | `D2_LOAD_USE` | Load-use 停顿 | 8 → 7 → 7 → 7 | x1=15 x2=30 Memory[0]=15 |
| D3 | `D3_PRIORITY` | 前递优先级 | 11 → 7 → 7 → 7 | x1=30 x2=60 |
| D4 | `D4_CONTROL` | 错误路径冲刷 | 12 → 10 → 10 → 10 | x3=0 x4=20 Memory[0]=0 |
| D5 | `D5_PREDICTION` | 预测与综合性能 | 78 → 56 → 42 → 42 | x3=55 Memory[0]=55 |

讲解要点：

- **P10 数据前递与 Load-use**：先跑 D1，前递模式下 4 次 Forward 事件、0 停顿；切到基准模式看到 4 个停顿周期。再跑 D2，停顿只剩 1 个周期，因为 Load 的数据在本周期 MEM 末才拿到，必须等一拍。
- **P12 错误路径冲刷**：跑 D4，停在冲刷那一拍，指出 `FlushD=1 / FlushE=1`，同时 x3 保持 0、`Memory[0]` 保持 0，说明被冲刷的 `addi` 和 `sw` 没有产生副作用。
- **P14 预测器学习过程**：跑 D5 的一位模式，指出 BHT 表项从 0 变 1 的过程；再用 E09 对比一位 84 周期 / 二位 82 周期、6 次 vs 5 次冲刷，说明饱和计数器为什么更稳。
- **P15 四种模式对比**：直接展示 6.4 与 6.5 两张表，强调 1.000 / 1.393 / 1.857 / 1.857 与 1.000 / 1.411 / 1.881 / 1.927。

---

## 九、复现步骤

```bash
# 方式一：走 CMake / Qt Creator
cmake -S . -B build -DBUILD_GUI=OFF -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure

# 方式二：命令行直接编译
g++ -std=c++17 -O2 -Iconfig -Iinclude -UNDEBUG \
    src/alu.cpp src/assembler.cpp src/branch_predictor.cpp src/control_unit.cpp \
    src/cpu.cpp src/hazard_unit.cpp src/instruction.cpp src/memory.cpp \
    src/pipeline.cpp src/registers.cpp src/statistics.cpp \
    tests/test_simulator.cpp -o test_simulator
./test_simulator
./test_simulator --bench
./test_simulator --demo
```