# ==========================================================
# RISC-V 五级流水线模拟器 自动化测试程序集
# 成员 B  第六阶段：联合测试
#
# 约定：
# 1. 每个用例用 "# ===== TEST: NAME =====" 与 "# ===== END TEST =====" 包围。
# 2. test_simulator.cpp 逐个提取用例，单独汇编、单独运行，
#    不会把整个文件当作一段连续程序执行。
# 3. 每个用例中的期望结果写在注释里，由测试程序断言。
# 4. 文件末尾为 PPT 演示程序，标记为 DEMO，不参与自动化测试。
# ==========================================================


# ===== TEST: I01_ACCEPTANCE =====
# 成员 A 的整机验收程序（Part1~Part8：独立指令/ALU/访存/RAW/Load-use/
# 控制冒险/JAL-JALR/循环），四个运行模式都必须通过，期望：
# x6=30 x7=30 x9=30 x10=40 x11=1 x12=50 x13=0xFFFFFFFF x14=0xFFFFFFFF
# x15=255 x16=10 x17=30 x18=40 x19=30 x20=25 x21=25 x22=50
# x24=100 x25=120 x26=200 x27=300 x28=400 x29=11 x30=11 x31=55
# Memory[0]=50 Memory[4]=255 Memory[8]=25 Memory[12]=55
# branchCount=11 retired=67
# Part 1: Independent instructions
addi x1, x0, 10
addi x2, x0, 20
addi x3, x0, 30
addi x4, x0, 40
addi x5, x0, 50
# Part 2: ALU
add x6, x1, x2
sub x7, x5, x2
and x8, x1, x2
or x9, x1, x2
slli x10, x1, 2
slt x11, x1, x2
# Part 3: Memory
sw x5, 0(x0)
lw x12, 0(x0)
addi x13, x0, -1
sb x13, 4(x0)
lb x14, 4(x0)
lbu x15, 4(x0)
# Part 4: RAW
addi x16, x0, 10
addi x17, x16, 20
add x18, x16, x17
sub x19, x18, x16
# Part 5: Load-use
addi x20, x0, 25
sw x20, 8(x0)
lw x21, 8(x0)
add x22, x21, x21
# Part 6: Control hazard
beq x1, x1, branch_target
addi x23, x0, 99
addi x23, x0, 88
branch_target:
addi x24, x0, 100
# Part 7: JAL/JALR
jal x25, function
addi x26, x0, 200
jal x0, function_end
function:
addi x27, x0, 300
jalr x0, 0(x25)
function_end:
addi x28, x0, 400
# Part 8: Loop
addi x29, x0, 1
addi x30, x0, 11
addi x31, x0, 0
sum_loop:
add x31, x31, x29
addi x29, x29, 1
bne x29, x30, sum_loop
sw x31, 12(x0)
# ===== END TEST =====


# ===== TEST: T01_ARITH =====
# 基础算术逻辑指令，期望：
# x3=32 x4=18 x5=1 x6=31 x7=30 x8=56 x10=7 x12=0xFFFFFFFF x13=1 x14=0
addi x1, x0, 25
addi x2, x0, 7
add  x3, x1, x2
sub  x4, x1, x2
and  x5, x1, x2
or   x6, x1, x2
xor  x7, x1, x2
addi x9, x0, 3
sll  x8, x2, x9
srl  x10, x8, x9
addi x11, x0, -8
sra  x12, x11, x9
slt  x13, x11, x2
sltu x14, x11, x2
# ===== END TEST =====


# ===== TEST: T02_IMM =====
# 立即数与符号扩展，期望：
# x1=0xFFFFFFFF x2=2047 x3=0xFFFFF800 x4=1 x5=0 x6=0xFFFFFFFF
# x7=0x7FF x8=0x400 x10=0xFFFFFF80 x11=0x0FFFFFFF x12=0x12345000
addi  x1, x0, -1
addi  x2, x0, 2047
addi  x3, x0, -2048
slti  x4, x1, 0
sltiu x5, x1, -1
xori  x6, x0, -1
andi  x7, x1, 0x7FF
ori   x8, x0, 0x400
srai  x10, x3, 4
srli  x11, x1, 4
lui   x12, 0x12345
# ===== END TEST =====


# ===== TEST: T03_MEMORY =====
# 字节、半字、字访存（小端序），期望：
# x3=0x12345678 x4=0x78 x5=0x78 x6=0x12 x7=0x5678 x8=0x1234
# x10=0xAABBCC00 x11=0x0000CC00 Memory[0x100]=0x12345678
addi x1, x0, 0x100
li   x2, 0x12345678
sw   x2, 0(x1)
lw   x3, 0(x1)
lb   x4, 0(x1)
lbu  x5, 0(x1)
lb   x6, 3(x1)
lh   x7, 0(x1)
lhu  x8, 2(x1)
li   x9, 0xAABBCCDD
sw   x9, 4(x1)
sb   x0, 4(x1)
lw   x10, 4(x1)
sh   x0, 6(x1)
lw   x11, 4(x1)
# ===== END TEST =====


# ===== TEST: T04_X0 =====
# x0 保护，期望：x0=0 x1=0 x2=5 x3=0 Memory[0]=0
addi x0, x0, 123
add  x1, x0, x0
addi x2, x0, 5
add  x0, x2, x2
add  x3, x0, x0
sw   x0, 0(x0)
# ===== END TEST =====


# ===== TEST: T05_NO_HAZARD =====
# 无冒险流水线，5条独立指令，期望：cycles=9 retired=5 停顿0 冲刷0
addi x1, x0, 1
addi x2, x0, 2
addi x3, x0, 3
addi x4, x0, 4
addi x5, x0, 5
# ===== END TEST =====


# ===== TEST: T06_RAW_FORWARDING =====
# RAW 数据前递，期望（Forwarding模式）：
# x1=10 x2=20 x3=10 cycles=7 stallCycles=0
# 期望（Baseline模式）：x1=10 x2=20 x3=10 cycles=11 stallCycles=4
addi x1, x0, 10
add  x2, x1, x1
sub  x3, x2, x1
# ===== END TEST =====


# ===== TEST: T07_FORWARD_PRIORITY =====
# 多重前递优先级，期望：x1=30 x2=60
# 若错误选择 MEM/WB 的旧值，x2 会得到 20
addi x1, x0, 10
addi x1, x1, 20
add  x2, x1, x1
# ===== END TEST =====


# ===== TEST: T08_LOAD_USE =====
# Load-use 冒险，运行前设置 Memory[0]=15，期望：
# x1=15 x2=30 cycles=7 stallCycles=1 loadUseStalls=1
lw  x1, 0(x0)
add x2, x1, x1
# ===== END TEST =====


# ===== TEST: T09_STORE_FORWARDING =====
# Store 数据前递，期望：Memory[0]=42 x1=42 停顿0
addi x1, x0, 42
sw   x1, 0(x0)
# ===== END TEST =====


# ===== TEST: T10_BRANCH_FLUSH =====
# 条件分支冲刷，期望：x1=10 x2=10 x3=0 x4=20 Memory[0]=0
# flushCount=1 flushedInstructions=2 branchCount=1
addi x1, x0, 10
addi x2, x0, 10
beq  x1, x2, target
addi x3, x0, 99
sw   x3, 0(x0)
target:
addi x4, x0, 20
# ===== END TEST =====


# ===== TEST: T11_JUMP =====
# JAL / JALR 跳转与链接，期望：x1=4 x2=99 x3=7 x4=20 x5=5
jal  x1, func
addi x2, x0, 99
jal  x0, done
func:
addi x3, x0, 7
jalr x4, 0(x1)
done:
addi x5, x0, 5
# ===== END TEST =====


# ===== TEST: T12_LOOP_SUM =====
# 循环累加 1+2+...+10，期望：
# x1=11 x2=11 x3=55 Memory[0]=55 retired=34 branchCount=10
addi x1, x0, 1
addi x2, x0, 11
addi x3, x0, 0
loop:
add  x3, x3, x1
addi x1, x1, 1
bne  x1, x2, loop
sw   x3, 0(x0)
# ===== END TEST =====


# ===== TEST: T16_DRAIN =====
# 流水线排空，6条独立指令，期望：cycles=10 retired=6 x6=6
addi x1, x0, 1
addi x2, x0, 2
addi x3, x0, 3
addi x4, x0, 4
addi x5, x0, 5
addi x6, x0, 6
# ===== END TEST =====


# ===== TEST: E01_RS2_FALSE_HAZARD =====
# 不使用 rs2 的指令不产生伪数据冒险
# x15 恰好等于 ADDI 立即数中的 rs2 字段（2047 的 bit24..20 为 15）
# 期望（Baseline模式）：停顿0 x3=0x7FF
addi x15, x0, 9
addi x3, x1, 2047
# ===== END TEST =====


# ===== TEST: E02_X0_NOT_SOURCE =====
# x0 不会成为前递来源，期望：x2=0 前递次数=0
addi x1, x0, 8
add  x2, x0, x0
# ===== END TEST =====


# ===== TEST: E08_JAL_LINK_FORWARD =====
# JAL 的 PC+4 前递，期望：x1=4 x2=4
jal  x1, next
next:
addi x2, x1, 0
# ===== END TEST =====

# ===== TEST: E09_NESTED_LOOP =====
# 嵌套循环：内层10次，外层2次，用于观察二位预测相对一位预测的优势
# 期望：x3=110 x1=11 x4=0
addi x4, x0, 2
addi x3, x0, 0
outer:
addi x1, x0, 1
addi x2, x0, 11
inner:
add  x3, x3, x1
addi x1, x1, 1
bne  x1, x2, inner
addi x4, x4, -1
bne  x4, x0, outer
# ===== END TEST =====


# ==========================================================
# 以下为 PPT 演示程序，不参与自动化测试
# ==========================================================

# ===== DEMO: D1_RAW =====
# 演示一：普通 RAW 冒险
# 期望 x1=10 x2=20 x3=10；开启前递7周期，关闭前递11周期
addi x1, x0, 10
add  x2, x1, x1
sub  x3, x2, x1
# ===== END DEMO =====


# ===== DEMO: D2_LOAD_USE =====
# 演示二：Load-use 冒险（运行前设置 Memory[0]=15）
# 期望 x1=15 x2=30；开启前递7周期，其中1周期停顿
lw  x1, 0(x0)
add x2, x1, x1
# ===== END DEMO =====


# ===== DEMO: D3_PRIORITY =====
# 演示三：前递优先级
# 期望 x1=30 x2=60
addi x1, x0, 10
addi x1, x1, 20
add  x2, x1, x1
# ===== END DEMO =====


# ===== DEMO: D4_CONTROL =====
# 演示四：控制冒险与错误路径冲刷
# 期望 x3=0 x4=20 Memory[0]=0
addi x1, x0, 10
addi x2, x0, 10
beq  x1, x2, target
addi x3, x0, 99
sw   x3, 0(x0)
target:
addi x4, x0, 20
# ===== END DEMO =====


# ===== DEMO: D5_PREDICTION =====
# 演示五：分支预测与综合性能
# 期望 x1=11 x2=11 x3=55 Memory[0]=55
# 完成指令数34，条件分支数10，实际跳转9次，不跳转1次
addi x1, x0, 1
addi x2, x0, 11
addi x3, x0, 0
loop:
add  x3, x3, x1
addi x1, x1, 1
bne  x1, x2, loop
sw   x3, 0(x0)
# ===== END DEMO =====