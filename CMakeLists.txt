cmake_minimum_required(VERSION 3.16)

# ==================================================
# 1. 项目基本配置
# ==================================================

project(
    RiscVPipelineSimulator
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# ==================================================
# 2. Qt自动构建配置
# ==================================================

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

option(BUILD_GUI "Build Qt GUI" ON)
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
endif()


# ==================================================
# 3. 模拟器核心模块
# ==================================================

add_library(riscv_core STATIC

    # 成员A：基础功能模块
    src/instruction.cpp
    src/assembler.cpp
    src/registers.cpp
    src/memory.cpp
    src/alu.cpp
    src/control_unit.cpp
    src/pipeline.cpp
    src/cpu.cpp

    # 成员B：优化与统计模块
    src/hazard_unit.cpp
    src/branch_predictor.cpp
    src/statistics.cpp
)

# 核心模块不依赖Qt
set_target_properties(riscv_core PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
)


# ==================================================
# 4. 核心模块头文件路径
# ==================================================

target_include_directories(riscv_core PUBLIC

    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)

target_compile_features(
    riscv_core PUBLIC cxx_std_17
)


# ==================================================
# 5. Qt图形化界面
# ==================================================

if(BUILD_GUI)
add_executable(riscv_simulator

    # 程序入口
    src/main.cpp

    # 成员A：主窗口
    gui/mainwindow.h
    gui/mainwindow.cpp
    gui/mainwindow.ui

    # 成员B：流水线可视化组件
    gui/pipeline_widget.h
    gui/pipeline_widget.cpp
)


# ==================================================
# 6. GUI头文件路径
# ==================================================

target_include_directories(
    riscv_simulator PRIVATE

    ${CMAKE_CURRENT_SOURCE_DIR}/gui
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)


# ==================================================
# 7. 链接核心模块与Qt库
# ==================================================

target_link_libraries(
    riscv_simulator PRIVATE

    riscv_core
    Qt6::Widgets
)


endif()

# ==================================================
# 8. 编译警告配置
# ==================================================

if(MSVC)

    target_compile_options(
        riscv_core PRIVATE
        /W4 /utf-8
    )

    if(BUILD_GUI)
    target_compile_options(
        riscv_simulator PRIVATE
        /W4 /utf-8
    )
    endif()

elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")

    target_compile_options(
        riscv_core PRIVATE
        -Wall -Wextra
    )

    if(BUILD_GUI)
    target_compile_options(
        riscv_simulator PRIVATE
        -Wall -Wextra
    )
    endif()

endif()

include(CTest)
if(BUILD_TESTING)
    foreach(test_name hazard_unit branch_predictor statistics cpu simulator)
        add_executable(test_${test_name} tests/test_${test_name}.cpp)
        set_target_properties(test_${test_name} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_link_libraries(test_${test_name} PRIVATE riscv_core)
        if(MSVC)
            target_compile_options(test_${test_name} PRIVATE /UNDEBUG /utf-8)
        else()
            target_compile_options(test_${test_name} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${test_name} COMMAND test_${test_name})
        set_tests_properties(${test_name} PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    endforeach()
endif()
