# STM32 Calendar

基于 `STM32F103C8Tx` 的 OLED 日历时钟项目。工程使用 STM32CubeMX 生成底层初始化代码，业务逻辑通过 `App/` 和 `Lib/` 目录维护，支持在 128x64 OLED 上显示日期、时间和星期，并通过旋转编码器进行时间设置。

## 功能

- 实时时钟显示：年月日、时分秒、星期。
- RTC 计时：使用 STM32F1 内置 RTC，时钟源为外部 LSE 32.768 kHz。
- OLED 显示：通过 I2C1 驱动 128x64 OLED，驱动芯片配置面向 CH1116。
- 旋转编码器交互：旋转调整当前选中的时间字段，按下切换字段或保存设置。
- 掉电保持初始化标记：使用备份寄存器 `RTC_BKP_DR1` 判断 RTC 是否已初始化，避免每次复位都重置时间。
- CMake 构建：提供 `Debug` 和 `Release` 两套 CMake Preset。

## 硬件

核心芯片：

- MCU：`STM32F103C8Tx`
- 系统时钟：HSE + PLL，主频 72 MHz
- RTC 时钟：LSE 32.768 kHz

外设连接：

| 模块 | STM32 引脚 | 说明 |
| --- | --- | --- |
| OLED SCL | PB6 | I2C1_SCL，400 kHz |
| OLED SDA | PB7 | I2C1_SDA，400 kHz |
| 旋转编码器 A | PA8 | TIM1_CH1 |
| 旋转编码器 B | PA9 | TIM1_CH2 |
| 旋转编码器按键 | PB15 | GPIO 输入，上拉，低电平按下 |
| USART2_TX | PA2 | 串口调试预留，115200 8N1 |
| USART2_RX | PA3 | 串口调试预留，115200 8N1 |
| SWDIO | PA13 | 调试/下载 |
| SWCLK | PA14 | 调试/下载 |

OLED I2C 地址在驱动中配置为 `0x7A`。

## 使用方式

正常模式下，OLED 显示当前日期、时间和星期：

```text
YYYY-MM-DD
HH:MM:SS
Weekday
```

旋转编码器操作：

| 操作 | 功能 |
| --- | --- |
| 按下旋钮 | 从正常显示进入时间设置模式 |
| 顺时针旋转 | 当前字段加 1 |
| 逆时针旋转 | 当前字段减 1 |
| 设置模式下按下旋钮 | 切换 年 -> 月 -> 日 -> 时 -> 分 -> 秒 |
| 秒字段按下旋钮 | 写入 RTC 并返回正常显示模式 |

设置模式下，当前字段下方会显示闪烁光标。

## 目录结构

```text
.
├── App/
│   ├── Inc/                 # 应用层头文件
│   └── Src/                 # 主任务与交互逻辑
├── Core/                    # STM32CubeMX 生成的核心代码
├── Drivers/                 # STM32 HAL / CMSIS 驱动
├── Lib/
│   ├── Inc/                 # OLED、RTC、旋钮等用户库头文件
│   └── Src/                 # OLED、RTC、旋钮等用户库实现
├── cmake/                   # CMake 工具链和 CubeMX 子工程
├── 2026_04_13_01-Calender.ioc
├── CMakeLists.txt
├── CMakePresets.json
├── startup_stm32f103xb.s
└── STM32F103XX_FLASH.ld
```

关键文件：

- `App/Src/task_main.c`：主循环任务、显示刷新、时间设置状态机。
- `Lib/Src/oled.c`：OLED 显存、绘图、文本显示和 I2C 发送。
- `Lib/Src/rtc_user.c`：RTC Unix 时间戳读写、首次初始化判断。
- `Lib/Src/knob_user.c`：TIM1 编码器读取、按键消抖和回调分发。
- `Core/Src/main.c`：HAL 初始化、外设初始化和主循环入口。

## 构建

依赖工具：

- CMake 3.22+
- Ninja
- `arm-none-eabi-gcc` 工具链
- STM32CubeMX，若需要重新生成外设代码

配置并构建 Debug 版本：

```powershell
cmake --preset Debug
cmake --build --preset Debug
```

构建 Release 版本：

```powershell
cmake --preset Release
cmake --build --preset Release
```

构建产物位于：

```text
build/Debug/
build/Release/
```

具体输出文件名跟 CMake 目标名一致：`2026_04_13_01-Calender`。

## 烧录

本工程未绑定固定烧录命令，可使用 ST-LINK、J-Link 或其他兼容调试器烧录构建产物。常见方式包括：

```powershell
STM32_Programmer_CLI -c port=SWD -w build/Debug/2026_04_13_01-Calender.elf -v -rst
```

如果使用 VS Code，可直接配合现有 `.vscode/` 配置、CMake Tools 和 Cortex-Debug 扩展进行构建与调试。

## RTC 说明

`Lib/Src/rtc_user.c` 使用 Unix 时间戳作为 RTC 计数器值：

- `RTC_USER_SetTime()`：将 `struct tm` 转为时间戳并写入 RTC 计数器。
- `RTC_USER_GetTime()`：读取 RTC 计数器并转为 `struct tm`。
- `RTC_USER_Init()`：检查备份寄存器初始化标记；未初始化时设置默认时间并写入标记。

默认首次初始化时间为：

```text
2026-02-01 22:59:10
```

如果需要重新写入默认时间，可清除 RTC 备份域或修改 `RTC_INIT_FLAG`。

## 注意事项

- OLED 驱动面向 CH1116/128x64 I2C 屏幕，若使用 SSD1306 或其他模块，可能需要调整初始化命令和 I2C 地址。
- 工程假设 RTC 使用外部 LSE 晶振，硬件上需要接入 32.768 kHz 晶振。
- `Core/Src/rtc.c` 中的 `MX_RTC_Init()` 只填充 RTC 句柄并提前返回，实际 `HAL_RTC_Init()` 由 `RTC_USER_Init()` 在首次初始化时调用，用于避免每次启动重置 RTC。
- 星期由 `gmtime()` 根据 RTC 计数器计算，设置时间时应确保日期有效。
- 仓库目前未包含根目录 `LICENSE`，第三方 HAL/CMSIS 组件保留其各自目录中的许可文件。

