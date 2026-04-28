# AGENTS.md - STM32F4Driver

Embedded bare-metal project for STM32F411 (Cortex-M4) smartcar firmware.

## Build Commands

```bash
# Requires arm-none-eabi toolchain in PATH
cmake --preset=Debug && cmake --build --preset=Debug
cmake --preset=Release && cmake --build --preset=Release
# Output: build/Debug/F411_Driver.elf or build/Release/F411_Driver.elf
```

Single file compilation: Edit `cmake/gcc-arm-none-eabi.cmake` if needed, then rebuild target.

## Project Structure

| Directory | Description |
|-----------|-------------|
| `Core/Src/` | STM32CubeMX HAL code (main.c, task.c, gpio.c, tim.c, usart.c, stm32f4xx_it.c) |
| `Core/Inc/` | Hardware definitions (main.h) |
| `Smartcar_Driver/Src/` | Custom drivers: motor, encoder, servo, ladrc, pid, irq |
| `Smartcar_Driver/Inc/` | Custom driver headers |
| `Vofa_By_Taseny/Src/` | VOFA protocol (command parsing, JustFloat sending) |
| `Vofa_By_Taseny/Inc/` | VOFA headers (protocol structures, command enums) |
| `cmake/` | ARM GCC toolchain config |

Entry point: `Core/Src/main.c` → `main()` → `task_init()` → `execute_tasks()`

## Code Style

### Braces and Indentation
- K&R style (1TBS): opening brace on same line
- 4 spaces for indentation (no tabs)
```c
void function(void)
{
    if (condition)
    {
        // code
    }
}
```

### Naming Conventions
| Type | Convention | Example |
|------|------------|---------|
| Functions | snake_case | `motor_init`, `set_motor_throttle` |
| Variables | snake_case | `speed_l`, `encoder_count` |
| Constants/Macros | UPPER_SNAKE_CASE | `MAX_THROTTLE`, `MOTOR_L_DIR_PIN` |
| Types/Structs | PascalCase | `LADRC_NUM`, `Velocity_PID_structure` |
| Enum values | PascalCase | `Command_Start`, `Direction_Forward` |

### Comments
- Use `/* */` for block comments, never `//` for multi-line
- Chinese comments for custom drivers (author, date, function description)
- English for VOFA protocol
```c
/*
 *函数名: motor_init
 *功能: 初始化电机PWM和方向引脚
 *入口参数: 无
 *返回参数: 无
 *作者: 王彦皓
 *创建日期: 2024/10/06
 */
```

### Types and Header Guards
- Use HAL types: `uint32_t`, `int32_t`, `float`, `double`
- Avoid `bool` - use `uint8_t` or `FlagStatus` from HAL
```c
#ifndef __HEADER_H__
#define __HEADER_H__
/* ... declarations ... */
#endif
```

## Hardware Configuration

### Pin Mapping (from main.h)
| Function | Pin | Timer/Peripheral |
|----------|-----|------------------|
| Motor L PWM | PA0 | TIM5_CH1 |
| Motor R PWM | PA1 | TIM5_CH2 |
| Motor L Dir | PB10 | GPIO |
| Motor R Dir | PB11 | GPIO |
| Encoder L A/B | PA5/PA6 | TIM2_CH1/CH2 |
| Encoder R A/B | PA7/PB0 | TIM3_CH1/CH2 |
| Servo PWM | PE9 | TIM1_CH1 |
| UART TX/RX | PA9/PA10 | USART1 |

### Timer Assignments
| Timer | Purpose | Frequency |
|-------|---------|-----------|
| TIM1 | Servo PWM | 300Hz |
| TIM2/TIM3 | Left/Right encoders | Quadrature |
| TIM5 | Motor PWM | 20kHz |
| TIM9 | Task scheduler | 5kHz (200μs base) |

### Clock Configuration
- HSE: 12MHz crystal, PLL: 96MHz system clock
- APB1: 48MHz (TIM5), APB2: 96MHz (TIM1, TIM9)

## Task Scheduler
TIM9 interrupt at 5kHz (200μs base) triggers periodic tasks via software counters:
| Period | Function | Purpose |
|--------|----------|---------|
| 1ms | task_1ms() | Encoder read, LADRC control, motor output |
| 5ms | task_5ms() | Reserved |
| 10ms | task_10ms() | VOFA command parsing |
| 20ms | task_20ms() | JustFloat data sending (8 channels) |
| 1000ms | task_1000ms() | LED toggle (status indicator) |

## VOFA Protocol

### Command Format
```
Header: 0x5A | Length: 1 byte | Command: 1 byte | Data: variable | CRC8: 1 byte
```
### Available Commands
- `Command_Start` (0x01): Start autonomous mode
- `Command_Stop` (0x02): Stop/strafe mode
- `Command_Speed` (0x03): Set target velocity
- `Command_Servo` (0x04): Set servo angle
### JustFloat Channels (8 channels at 20ms)
0. Left velocity (m/s) | 1. Right velocity (m/s) | 2. Left target (m/s) | 3. Right target (m/s)
4. Servo angle (deg) | 5-7. Reserved

## Common Patterns

### Adding a New Driver
1. Create `Smartcar_Driver/Src/new_driver.c` and `.h`
2. Declare `void new_driver_init(void);`
3. Add init call in `task_init()` in task.c
4. Add periodic call in appropriate task function if needed

### Preserving User Code Blocks
Core/Src/ files are STM32CubeMX generated - only edit inside:
```c
/* USER CODE BEGIN xxx */
/* Your code here */
/* USER CODE END xxx */
```

### Hardware Access
- HAL GPIO: `HAL_GPIO_WritePin(PORT, PIN, state)`
- HAL PWM: `HAL_TIM_PWM_Start(&htimX, TIM_CHANNEL_X)`
- Microsecond delay: `delay_us(100);` (busy-wait in main.c)
- Custom registers: `*(volatile uint32_t*)addr` pattern

## Debugging
```bash
# OpenOCD (ST-Link)
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "program build/Debug/F411_Driver.elf verify reset exit"
# STM32CubeProgrammer
STM32_Programmer_CLI -c port=SWD -d build/Debug/F411_Driver.elf 0x08000000
```
### Common Issues
- Motor not running: Check PWM duty cycle, direction pins, TIM5 enable
- Encoder stuck: Verify quadrature signal on TIM2/TIM3
- VOFA no response: Check UART connection, baud rate (115200), ground
### LED Status
- 1000ms toggle indicates scheduler is running; if LED stops, check 1ms task loop

## No Testing/Linting
This is a bare-metal embedded project with no test framework. No `.clang-format`,
`.clang-tidy`, or other linting tools are configured - follow the code style above.