cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME F411_Driver)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# ==========================================
# --- 新增的交叉编译配置开始 (解决链接报错) ---
# ==========================================
# 1. 声明目标系统为无操作系统的裸机系统 (Generic)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 2. 告诉 CMake 测试编译器时只测试生成静态库，不要尝试链接 Windows .exe 文件
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
# ==========================================
# --- 新增的交叉编译配置结束 ---
# ==========================================

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
        # Add user defined library search paths
)

# Add sources to executable

file(GLOB_RECURSE USER_SRC_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/Smartcar_Driver/Src/*.c"
        "${CMAKE_SOURCE_DIR}/Vofa_By_Taseny/Src/*.c"
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
        # 2. 引入扫描到的自定义文件夹下的文件
        ${USER_SRC_FILES}

        # 3. 对于在 Core/Src 下您自己手动新建的文件（如 task.c），单独添加即可
        ${CMAKE_SOURCE_DIR}/Core/Src/task.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        # Add user defined include paths
        ${CMAKE_SOURCE_DIR}/Smartcar_Driver/Inc
        ${CMAKE_SOURCE_DIR}/Core/Inc
        ${CMAKE_SOURCE_DIR}/Vofa_By_Taseny/Inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
        stm32cubemx
        -lm

        # Add user defined libraries
)