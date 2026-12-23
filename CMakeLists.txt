# SPDX-FileCopyrightText: 2026 Zefyro-N
# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.20)
project(JiMiFightCpp VERSION 0.8.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    add_compile_options(/utf-8 /W3)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX _USE_MATH_DEFINES)
else()
    add_compile_options(-Wall -Wextra)
endif()

# 优先使用仓库内置的 SFML 2.6.1（third_party/），开箱即用；
# 也可通过 -DSFML_DIR=<SFML>/lib/cmake/SFML 指定系统 SFML 2.6。
set(JIMI_SFML_VENDOR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SFML-2.6.1")
if(NOT SFML_DIR AND EXISTS "${JIMI_SFML_VENDOR_DIR}/lib/cmake/SFML/SFMLConfig.cmake")
    set(SFML_DIR "${JIMI_SFML_VENDOR_DIR}/lib/cmake/SFML" CACHE PATH "SFML 2.6 CMake config directory")
endif()
find_package(SFML 2.6 COMPONENTS system window graphics audio REQUIRED)

# ── 核心静态库：与界面/平台无关的逻辑、动画、音频、资源、路径 ──
set(JIMI_CORE_SOURCES
    src/core/fighter.cpp
    src/core/input.cpp
    src/core/match.cpp
    src/core/skills.cpp
    src/core/states.cpp
    src/core/stats.cpp
    src/animations.cpp
    src/assets.cpp
    src/audio/audio.cpp
    src/content.cpp
    src/platform/winutil.cpp
)
add_library(jimi_core STATIC ${JIMI_CORE_SOURCES})
target_include_directories(jimi_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(jimi_core PUBLIC cxx_std_17)
target_link_libraries(jimi_core PUBLIC sfml-audio sfml-system)
set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT JiMiFightCpp)

# ── 游戏可执行文件：入口 / 场景流程 / SFML 渲染视图 ──
add_executable(JiMiFightCpp
    src/main.cpp
    src/flow.cpp
    src/views/renderer.cpp
    src/views/sprite_fighter.cpp
    src/views/theme.cpp
)
target_link_libraries(JiMiFightCpp PRIVATE jimi_core sfml-graphics sfml-window)

# Windows 下使用 GUI 子系统，双击运行不弹出黑色控制台窗口（保留 main 入口）
if(WIN32)
    if(MSVC)
        target_link_options(JiMiFightCpp PRIVATE "/SUBSYSTEM:WINDOWS" "/ENTRY:mainCRTStartup")
    else()
        target_link_options(JiMiFightCpp PRIVATE "-mwindows")
    endif()
endif()

# Visual Studio 调试工作目录（素材路径解析更稳）
set_target_properties(JiMiFightCpp PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# ── 单元测试 ──
enable_testing()
add_executable(jimi_tests
    tests/test_main.cpp
    tests/test_input_content.cpp
    tests/test_combat.cpp
    tests/test_skills.cpp
    tests/test_combo_duel.cpp
    tests/test_animations_audio_assets.cpp
)
target_link_libraries(jimi_tests PRIVATE jimi_core)
target_include_directories(jimi_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_test(NAME jimi_tests COMMAND jimi_tests)

set_target_properties(JiMiFightCpp jimi_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# 构建后把素材复制到可执行文件旁，使 build 输出目录可直接独立运行 / 打包
add_custom_command(TARGET JiMiFightCpp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:JiMiFightCpp>/assets"
    COMMENT "Copy game assets next to JiMiFightCpp"
)

# 运行所需 SFML DLL 复制到可执行文件旁（Windows；包含 Release/Debug 两套与 openal32）
if(WIN32 AND DEFINED SFML_DIR)
    get_filename_component(SFML_BIN_DIR "${SFML_DIR}/../../../bin" ABSOLUTE)
    if(EXISTS "${SFML_BIN_DIR}")
        file(GLOB SFML_DLLS "${SFML_BIN_DIR}/sfml-*.dll" "${SFML_BIN_DIR}/openal32.dll")
        foreach(tgt JiMiFightCpp jimi_tests)
            add_custom_command(TARGET ${tgt} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        ${SFML_DLLS} "$<TARGET_FILE_DIR:${tgt}>"
                COMMENT "Copy SFML runtime DLLs next to ${tgt}")
        endforeach()
    endif()
endif()
