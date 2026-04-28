# STM32F4Driver 雷达探测小车下位机

基于 STM32F411 的智能小车控制系统，与上位机 RDKX5 配合实现雷达探测功能。

---

## 目录

- [硬件配置](#硬件配置)
- [项目结构](#项目结构)
- [VOFA 命令详解](#vofa-命令详解)
  - [命令帧格式](#命令帧格式)
  - [命令类型](#命令类型)
  - [命令ID](#命令id)
  - [操作对象](#操作对象-仅speed类型有效)
  - [常用命令示例](#常用命令示例)
- [数据发送说明](#数据发送说明)
- [VOFA 上位机配置](#vofa-上位机配置)
- [移植指南](#移植指南)

---

## 硬件配置

| 参数 | 说明 |
|------|------|
| MCU | STM32F411CEU6 |
| 晶振 | 12MHz HSE |
| 主频 | 96MHz PLL |
| 串口 | USART1 (115200波特率) |
| 电机驱动 | TIM5 PWM (20kHz) |
| 编码器 | TIM2 / TIM3 |
| 舵机 | TIM4 CH1 |

F4主板_v02.eprj2为嘉立创EDA工程文件，可以使用嘉立创直接打开。主板上预留了oled，flash和陀螺仪接口，如果有需要可以自行开发。

---

## 项目结构

```
STM32F4Driver/
├── Core/                          # STM32CubeMX生成代码
│   ├── Src/
│   │   ├── main.c                # 程序入口
│   │   ├── task.c                # 任务调度系统
│   │   ├── usart.c               # 串口DMA配置
│   │   └── tim.c                 # 定时器配置
│   └── Inc/
│       └── task.h
│
├── Smartcar_Driver/Src/ # 自定义驱动
│ ├── motor.c # 电机驱动 (TIM5 PWM)
│ ├── encoder.c # 编码器 (TIM2/TIM3)
│ ├── servo.c # 舵机驱动 (TIM1)
│ ├── step.c # 信号发生器 (速度环调参)
│ ├── ladrc.c # LADRC自抗扰控制器
│ └── pid.c # PID控制器 (预留)
│
└── Vofa_By_Taseny/               # VOFA通信协议
    ├── Src/
    │   └── vofa.c                # 协议实现
    └── Inc/
        └── vofa.h                # 接口定义
```

### 任务调度

系统基于 TIM9 实现多周期任务调度：

| 周期 | 功能 |
|------|------|
| 1ms | 编码器读取、LADRC控制、电机输出 |
| 5ms | (预留) |
| 10ms | VOFA命令解析 |
| 20ms | JustFloat数据发送 |
| 1000ms | LED状态指示 |

### 信号发生器（调参用）

step.c 模块用于产生测试信号，便于速度环调参。支持三种信号模式：

| 模式 | 宏定义 | 说明 |
|------|--------|------|
| 阶跃 | `STEP_MODE_STEP` (3) | 目标值跳变，测试阶跃响应 |
| 斜坡 | `STEP_MODE_RAMP` (1) | 目标值线性上升/下降 |
| 正弦 | `STEP_MODE_SINE` (2) | 目标值正弦变化，用于频率响应测试 |

**使用方法**（参考 task.c.bak_ladrc）：

```c
// 初始化（在 task_init 中）
step_init();
step_set_mode(STEP_MODE_RAMP);
step_set_ramp_param(80.0f, 1000.0f, 3000.0f, 1000.0f, 3000.0f);
// 参数：目标值80，上升1s，保持3s，下降1s，停止3s

// 周期调用（在 task_10ms 中，每10ms调用一次）
step_update();
step_target = step_get_target();

// 正弦波模式示例
step_set_mode(STEP_MODE_SINE);
step_set_sine_param(80.0f, 2000.0f, 0.0f);
// 参数：幅值80，周期2s，直流偏移0

// 阶跃模式示例
step_set_mode(STEP_MODE_STEP);
step_set_step_param(80.0f, 2000.0f, 2000.0f);
// 参数：目标值80，高电平2s，低电平2s
```

---

## VOFA 命令详解

### 命令帧格式

```
@ + 命令类型 + 命令ID + 操作对象 + = + 4字节浮点数据 + ! + #
```

**帧长度**: 10 字节

**示例**: `@E1P=51.64!#`

| 位置 | 内容 | 说明 |
|------|------|------|
| 0 | `@` | 帧头 |
| 1 | 命令类型 | E 或 S |
| 2 | 命令ID | 1/2/3 |
| 3 | 操作对象 | P/I/D (仅SPEED类型) |
| 4 | `=` | 分隔符 |
| 5-8 | 浮点数据 | IEEE 754 小端序 |
| 9 | `!` | (帧尾第一个字节) |
| - | `#` | (帧尾第二个字节) |

---

### 命令类型

| 字符 | 含义 | 说明 |
|------|------|------|
| `E` | EX类型 | 直接执行命令 (设置目标值) |
| `S` | SPEED类型 | LADRC参数调整 |

---

### 命令ID

| 字符 | 含义 | 说明 |
|------|------|------|
| `1` | Left | 左电机 |
| `2` | Right | 右电机 |
| `3` | Servo | 舵机 |

---

### 操作对象 (仅SPEED类型有效)

| 字符 | LADRC参数 | 说明 |
|------|----------|------|
| `P` | wc | 控制器带宽 (Controller Bandwidth) |
| `I` | w0 | 观测器带宽 (Observer Bandwidth) |
| `D` | b0 | 扰动补偿增益 (Disturbance Compensation) |

---

### 常用命令示例

#### EX类型命令 - 设置目标值

```
设置左电机目标速度为 500:
@E1=500!#

设置右电机目标速度为 -300 (倒车):
@E2=-300!#

设置舵机角度为 90 度:
@E3=90!#
```

#### SPEED类型命令 - 调整LADRC参数

```
调整左电机控制器带宽 wc = 51.64:
@S1P=51.64!#

调整左电机观测器带宽 w0 = 159.13:
@S1I=159.13!#

调整左电机扰动补偿 b0 = 676.0:
@S1D=676.0!#

调整右电机控制器带宽 wc = 51.64:
@S2P=51.64!#

调整右电机观测器带宽 w0 = 159.13:
@S2I=159.13!#

调整右电机扰动补偿 b0 = 676.0:
@S2D=676.0!#
```

---

## 数据发送说明

系统通过 JustFloat 协议向上位机发送实时数据，共 8 个通道：

| 通道 | 数据 | 说明 |
|------|------|------|
| CH1 | 左轮速度 | 编码器测量的实际速度 |
| CH2 | 右轮速度 | 编码器测量的实际速度 |
| CH3 | 左轮目标值 | LADRC 期望值 |
| CH4 | 右轮目标值 | LADRC 期望值 |
| CH5 | 左轮观测值z1 | ESO 观测状态1 |
| CH6 | 右轮观测值z1 | ESO 观测状态1 |
| CH7 | 左轮输出u | LADRC 控制器输出 |
| CH8 | 右轮输出u | LADRC 控制器输出 |

**帧尾**: `00 00 80 7F` (JustFloat 协议标准帧尾)

---

## VOFA 上位机配置

### 串口配置

| 参数 | 值 |
|------|------|
| 波特率 | 115200 |
| 数据位 | 8 |
| 停止位 | 1 |
| 校验位 | 无 |

### 新建命令

1. 点击 VOFA 工具栏 `+` → `新建命令`
2. 根据命令帧格式编辑命令
3. **重要**: 编辑完成后切换为 HEX 模式保存

### 命令绑定到控件

1. 在控件上右键单击
2. 选择 `绑定命令`
3. 选择已保存的命令即可

---

## 移植指南

### 串口发送接口

如需更换串口，在 `Vofa_By_Taseny/Src/vofa.c` 中修改：

```c
static void uart_send_bytes(uint8_t *ptr_bytes, uint8_t psize)
{
    while (psize) {
        HAL_UART_Transmit(&huart1, ptr_bytes, 1, HAL_MAX_DELAY);  // 修改此处
        ptr_bytes++;
        psize--;
    }
}
```

### 串口接收配置

在 `Core/Src/main.c` 中初始化 DMA 接收：

```c
HAL_UART_Receive_DMA(&huart1, CMD_structure.uart_rx_data_packet, UART_BUFFER_SIZE);
```

---

## 默认参数

LADRC 控制器默认参数：

| 参数 | 左电机 | 右电机 |
|------|--------|--------|
| wc | 51.64 | 51.64 |
| w0 | 159.13 | 159.13 |
| b0 | 676.0 | 676.0 |
| h | 0.001 | 0.001 |
| r | 124.0 | 124.0 |

---

## 构建命令

```bash
# Debug 构建
cmake --preset=Debug
cmake --build --preset=Debug

# 输出: build/Debug/F411_Driver.elf
```
本设计在Clion运行，如果是其他ide请自行探索烧录方法

---

## 注意事项

1. **上位机RDKX5负责雷达数据处理**，下位机不直接读取雷达传感器
2. LADRC 参数调优可通过 VOFA 实时修改，观察通道5-8的数据变化
3. 电机方向已做反转处理，右轮输出取反
4. JustFloat 数据发送周期为 20ms
5. 主板上预留了oled，flash和陀螺仪接口，如果有需要可以自行开发

---

## 鸣谢

本项目使用的 [Vofa_By_Taseny](./Vofa_By_Taseny/) 模块基于开源项目 [CWNU-SmartCar-Lab/vofa_uart](https://github.com/CWNU-SmartCar-Lab/vofa_uart) 修改使用。