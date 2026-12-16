# stm32-learm-chassis

基于 STM32F1 系列微控制器的 LeArm 机械臂与四轮移动底盘控制工程，包含机械臂正逆运动学解算、舵机控制、麦克纳姆轮与差速底盘控制，以及多种传感器和外设驱动。

工程采用 C 语言开发，基于 STM32 HAL 库，使用 STM32CubeMX 管理外设配置，提供 Keil MDK 工程文件，便于嵌入式机器人控制系统的学习、调试与二次开发。

## 目录

- [功能特性](#功能特性)
- [目录结构](#目录结构)
- [环境与依赖](#环境与依赖)
- [快速上手](#快速上手)
- [核心模块说明](#核心模块说明)
- [常见问题](#常见问题)
- [开源协议](#开源协议)

## 功能特性

| 模块 | 功能说明 |
| --- | --- |
| 机械臂控制 | LeArm 机械臂控制，最多支持 6 个舵机 |
| 运动学解算 | 机械臂正向与逆向运动学解算，包含连杆长度和关节角度限制参数 |
| 底盘控制 | 提供麦克纳姆轮底盘与差速底盘控制模块 |
| 执行器驱动 | PWM 舵机、串行总线舵机、电机模块及传送带等驱动 |
| 传感器 | 超声波测距、避障、触摸、ADC 采样及 QMI8658 惯性传感器驱动 |
| 显示与交互 | OLED 显示、LED 指示、蜂鸣器及 PS2 手柄适配代码 |
| 存储与中间件 | W25Q64 Flash 驱动、LwRB 环形缓冲区及 U8g2 图形库 |

> 上表列出仓库包含的功能模块。实际启用的功能取决于 `Core/Src/main.c` 中的初始化流程、控制逻辑及硬件连接。

## 目录结构

```text
stm32-learm-chassis/
├── Core/                          # STM32 核心代码与外设配置
│   ├── Inc/                       # 外设声明、HAL 配置及中断头文件
│   └── Src/                       # 主程序、外设初始化及中断处理
├── Hiwonder/                      # 机器人控制与外设驱动
│   ├── Arm/                       # 机械臂控制与运动学解算
│   │   ├── Inc/
│   │   └── src/
│   ├── Chassis/                   # 麦克纳姆轮与差速底盘控制
│   ├── Middlewares/               # LwRB 环形缓冲区
│   ├── Peripherals/               # 传感器、执行器及显示设备驱动
│   ├── Portings/                  # 应用、手柄、LED 和舵机适配代码
│   ├── Third_Party/
│   │   └── U8g2/                  # 显示与图形库
│   └── global.h                   # 公共头文件
├── MDK-ARM/                       # Keil MDK 工程
│   ├── LeArm.uvprojx              # µVision 工程文件
│   └── startup_stm32f103xb.s      # STM32F103xB 启动文件
├── LeArm.ioc                      # STM32CubeMX 配置文件
├── .gitignore                     # Git 忽略规则
├── LICENSE                        # 开源协议
└── README.md                      # 项目使用指南
```

## 环境与依赖

### 软件环境

| 软件或组件 | 用途 |
| --- | --- |
| [STM32CubeMX](https://www.st.com/en/development-tools/stm32cubemx.html) | 查看硬件配置、生成初始化代码及补全官方驱动库 |
| [STM32CubeF1](https://www.st.com/en/embedded-software/stm32cubef1.html) | 提供 STM32F1 系列 HAL、CMSIS 等官方组件 |
| [Keil MDK](https://www.keil.com/mdk5/) | 工程管理、编译、下载与调试 |
| Keil STM32F1xx Device Family Pack | 提供目标芯片设备支持 |
| [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) | 可选，用于独立烧录固件及检查设备连接 |

建议优先使用与 `LeArm.ioc` 和 `LeArm.uvprojx` 中配置相匹配的固件包及编译器版本。仓库未明确指定经过验证的工具版本组合。

### 硬件准备

- 与 `LeArm.ioc` 配置匹配的 STM32F1 控制板。工程包含 STM32F103xB 启动文件，具体芯片型号以 CubeMX 配置为准。
- 与控制板兼容的下载调试器，例如 ST-LINK。
- 按需准备 LeArm 机械臂、舵机、四轮底盘、电机驱动模块及相关传感器。
- 满足控制板、舵机及电机额定电压和电流要求的电源。

### 依赖管理

**仓库未包含完整的 STM32 HAL、CMSIS 官方驱动库及编译产物。** 首次构建前，需要通过 `LeArm.ioc` 生成缺失的官方依赖，或在本地已有完整依赖的环境中打开 Keil 工程。

仓库已包含 `Hiwonder/` 下的控制代码、外设驱动、LwRB 和 U8g2 源码，无需单独下载这些已收录的文件。

## 快速上手

### 1. 获取工程

通过 GitHub 的 **Code → Download ZIP** 下载并解压仓库，或使用 Git 克隆仓库。

```bash
git clone <仓库地址>
cd stm32-learm-chassis
```

将 `<仓库地址>` 替换为当前仓库的实际克隆地址。

### 2. 使用 STM32CubeMX 补全依赖

如果本地工程已具备完整的 HAL 和 CMSIS 依赖，且 Keil 工程中的引用路径有效，可直接进入下一步。

1. 在 STM32CubeMX 中打开根目录下的 [`LeArm.ioc`](LeArm.ioc)。
2. 按提示安装对应版本的 STM32CubeF1 固件包，也可通过 **Help → Manage embedded software packages** 安装。
3. 检查目标芯片、引脚分配、时钟树及外设配置，确认与实际控制板一致。
4. 在 **Project Manager** 中确认工程名称、输出目录及工具链，工具链选择 **MDK-ARM**，并使用与现有工程兼容的版本。
5. 在 **Code Generator** 中选择将所需的官方库文件复制到工程目录，并启用保留用户代码的选项。
6. 点击 **GENERATE CODE** 生成代码。
7. 确认生成的官方依赖目录包含以下内容。

```text
Drivers/
├── CMSIS/
└── STM32F1xx_HAL_Driver/
```

> **重新生成前请备份现有工程。** CubeMX 可能覆盖 `USER CODE BEGIN` 与 `USER CODE END` 标记之外的自定义代码，也可能修改 Keil 工程配置。建议先提交本地更改或在工程副本中生成，再检查 `Core/` 和 `MDK-ARM/` 的差异，保留原有应用逻辑及 `Hiwonder/` 模块的工程引用。

### 3. 使用 Keil MDK 编译

1. 打开 [`MDK-ARM/LeArm.uvprojx`](MDK-ARM/LeArm.uvprojx)。
2. 如提示缺少设备支持包，通过 **Pack Installer** 安装 STM32F1xx 对应的设备包。
3. 在 **Options for Target** 中检查目标芯片及编译器配置。
4. 确认工程已包含所需的 HAL、CMSIS、`Core/` 和 `Hiwonder/` 源文件及头文件搜索路径。
5. 选择 **Project → Rebuild all target files**，完整编译工程。
6. 检查 **Build Output**，确认编译和链接均无错误。

如需生成 HEX 文件，在 **Options for Target → Output** 中勾选 **Create HEX File**，然后重新编译。输出目录以 Keil 工程配置为准。

### 4. 连接硬件并烧录

1. 对照 `LeArm.ioc` 和控制板原理图核对引脚、供电及外设连接。
2. 使用 ST-LINK 等调试器连接目标控制板，核对 SWDIO、SWCLK、GND 及目标电压参考连接。
3. 在 **Options for Target → Debug** 中选择实际使用的调试器，并检查调试接口设置。
4. 在 **Utilities** 中确认 Flash 下载配置与目标芯片匹配。
5. 点击 **Download** 下载固件，完成后复位控制板或启动调试会话。

### 5. 首次运行与验证

首次运行前，建议阅读 [`Core/Src/main.c`](Core/Src/main.c)，确认当前启用的外设、模块初始化顺序及主循环逻辑。

- **控制板**：先检查供电和调试连接，通过断点确认程序能够完成初始化并进入主循环。
- **机械臂**：核对舵机类型、安装方向、零位和关节限位，预留足够的运动空间。
- **移动底盘**：首次测试时将车轮架空，低速检查电机顺序和转向，再进行落地测试。
- **传感器与显示设备**：按实际连接情况逐项验证通信、采样和显示功能。

> 舵机及电机的启动电流可能较大。请使用符合硬件规格的供电方案，按电路要求共地，避免通过调试器或控制板的低电流供电引脚直接驱动大功率负载。

## 核心模块说明

### 机械臂与运动学

机械臂相关代码位于 [`Hiwonder/Arm/`](Hiwonder/Arm/)。

| 文件 | 说明 |
| --- | --- |
| [`robot_arm.h`](Hiwonder/Arm/Inc/robot_arm.h) | 舵机数量、默认位置及坐标范围配置 |
| [`robot_arm.c`](Hiwonder/Arm/src/robot_arm.c) | 机械臂控制实现 |
| [`kinematics.h`](Hiwonder/Arm/Inc/kinematics.h) | 连杆长度、关节角度限制及运动学接口 |
| [`kinematics.c`](Hiwonder/Arm/src/kinematics.c) | 正逆运动学解算实现 |

当前 `kinematics.h` 中定义的连杆长度按机械臂底部向上排列。

| 参数 | 长度（cm） |
| --- | ---: |
| `LINKAGE_1` | 2.89 |
| `LINKAGE_2` | 10.43 |
| `LINKAGE_3` | 8.90 |
| `LINKAGE_4` | 17.70 |

更换机械臂结构或舵机后，应重新核对连杆尺寸、关节角度限制及坐标范围，避免直接沿用不匹配的参数。

### 四轮底盘

底盘控制代码位于 [`Hiwonder/Chassis/`](Hiwonder/Chassis/)，包含两种底盘实现。

| 底盘类型 | 接口文件 | 实现文件 |
| --- | --- | --- |
| 麦克纳姆轮底盘 | [`mecanum_chassis.h`](Hiwonder/Chassis/Inc/mecanum_chassis.h) | [`mecanum_chassis.c`](Hiwonder/Chassis/Src/mecanum_chassis.c) |
| 差速底盘 | [`differential_chassis.h`](Hiwonder/Chassis/Inc/differential_chassis.h) | [`differential_chassis.c`](Hiwonder/Chassis/Src/differential_chassis.c) |

麦克纳姆轮底盘头文件公开以下接口。

```c
void mecanum_chassis_init(void);
void mecanum_chassis_run(uint16_t angle, uint8_t speed, int8_t rot, bool drift);
```

`mecanum_chassis_init()` 用于底盘初始化，`mecanum_chassis_run()` 提供运动控制入口。调用前请查阅对应的 `.c` 文件，确认角度定义、速度范围、旋转方向及 `drift` 参数的具体行为。

### 外设与硬件适配

- [`Hiwonder/Peripherals/`](Hiwonder/Peripherals/) 包含舵机、电机、传感器、显示及存储等外设驱动。
- [`Hiwonder/Portings/`](Hiwonder/Portings/) 包含应用、PS2 手柄、LED 和 PWM 舵机相关适配代码。
- [`Core/Src/`](Core/Src/) 包含 GPIO、ADC、DMA、I2C、SPI、定时器及串口等外设初始化代码。

移植到其他控制板时，建议先在 CubeMX 中核对外设实例和引脚映射，再检查硬件适配代码与上层控制模块的对应关系。

## 常见问题

### 编译时找不到 `stm32f1xx_hal.h` 或 `core_cm3.h`

检查 STM32CubeF1 固件包是否安装完整，以及 `Drivers/` 目录是否已生成。在 Keil 的 **Options for Target → C/C++ → Include Paths** 中检查 HAL、CMSIS 核心头文件及芯片设备头文件的搜索路径。

### 重新生成代码后出现头文件缺失或链接错误

检查 CubeMX 是否修改了 Keil 工程中的自定义分组、源文件列表及头文件搜索路径。对照生成前的工程，恢复缺失的 `Hiwonder/` 模块引用，并检查主程序中的自定义代码是否保留。

### Keil 提示缺少编译器或设备支持包

通过 **Pack Installer** 安装对应的 STM32F1xx 设备支持包，并检查工程指定的 Arm 编译器是否已安装。切换编译器版本后，应重新完整构建并检查警告信息。

### 固件下载成功后机械臂或底盘没有动作

检查主程序是否初始化并调用了对应的控制模块，随后核对执行器供电、通信接口、引脚映射及驱动模块连接。可通过调试器设置断点，逐步确认程序是否执行到相应的控制逻辑。

## 开源协议

本项目采用 [MIT License](LICENSE) 开源。使用、修改和分发时，请保留协议要求的版权声明和许可声明。

仓库中的第三方组件及通过 STM32CubeMX 生成的官方库文件遵循各自适用的许可条款，使用和分发前请查阅对应的许可声明。
