# AGENTS.md - STM32F4Driver

Embedded bare-metal project for STM32F411 (Cortex-M4) smartcar firmware.

## Build Commands

```bash
# Requires arm-none-eabi toolchain in PATH
cmake --preset=Debug
cmake --build --preset=Debug

# Output: build/Debug/F411_Driver.elf
```

## Project Structure

- `Core/` - STM32CubeMX generated HAL code (main.c, gpio.c, tim.c, etc.)
- `Smartcar_Driver/Src/` - Custom drivers: motor, encoder, servo, pid, irq
- `Vofa_By_Taseny/` - VOFA communication protocol (serial data framing)
- `cmake/gcc-arm-none-eabi.cmake` - Cross-compiler toolchain config

## Key Conventions

- User code: Add `.c` files to `Smartcar_Driver/Src/` or `Core/Src/task.c`
- Entry point: `Core/Src/main.c` → `main()` → `task_init()` → `execute_tasks()`
- Task scheduler: 5ms, 10ms, 20ms, 1000ms periodic tasks via TIM9
- User sections marked `/* USER CODE BEGIN/END */` - preserve these
- HAL/Delay: `delay_us()` in main.c for microsecond delays

## No Testing

This is a bare-metal embedded project with no test framework.