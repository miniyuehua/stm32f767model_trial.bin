# STM32F767IGT6 HAL + CMake + Ninja 模板工程

基于 STM32CubeMX 生成的 STM32F767IGT6 裸机 HAL 工程，配套 GitHub Actions 持续集成：
在 Linux 云端交叉编译，产出 `firmware.elf` / `firmware.bin` / `firmware.hex` 构件。

- MCU：STM32F767IGT6（Cortex-M7，1024K Flash / 512K RAM）
- 工具链：Arm GNU Toolchain **13.3.Rel1**（`arm-none-eabi-gcc`）
- 构建系统：CMake ≥ 3.22 + Ninja
- 日志后端：SEGGER RTT（`LOG_BACKEND=1`）/ UART（`LOG_BACKEND=2`）

---

## 目录结构

```
.
├── Core/                     # CubeMX 生成的启动代码、HAL 配置、用户代码
│   ├── Inc/
│   └── Src/
├── BSP/                      # 板级支持包（LED / 按键 / 日志）
│   ├── inc/
│   └── src/
├── Middlewares/SEGGER_RTT/   # RTT 日志中间件
├── Drivers/                  # STM32F7xx HAL 驱动 + CMSIS（已裁剪，仅保留 F767 所需）
├── cmake/
│   ├── gcc-arm-none-eabi.cmake      # 交叉编译 toolchain 文件
│   └── stm32cubemx/CMakeLists.txt   # CubeMX 生成源码清单
├── tools/rtt_monitor.py      # 主机端 RTT 终端监视器
├── startup_stm32f767xx.s
├── stm32f767igtx_flash.ld
├── CMakeLists.txt
├── CMakePresets.json
└── .github/workflows/ci.yml  # GitHub Actions CI
```

---

## 本地构建

需要 `arm-none-eabi-gcc` 在 `PATH` 中。

```bash
# 配置（Debug）
cmake --preset Debug

# 编译
cmake --build --preset Debug --parallel

# 产物
build/Debug/cmakef767ing.elf
build/Debug/cmakef767ing.map
```

等价的显式写法（不依赖 preset）：

```bash
cmake -S . -B build/Debug -G Ninja \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
cmake --build build/Debug --parallel
```

启用 ccache 加速（CI 采用的方式）：

```bash
cmake --preset Debug -DCMAKE_C_COMPILER_LAUNCHER=ccache
```

---

## 生成可烧录产物

```bash
mkdir -p artifacts
arm-none-eabi-objcopy -O binary build/Debug/cmakef767ing.elf artifacts/firmware.bin
arm-none-eabi-objcopy -O ihex   build/Debug/cmakef767ing.elf artifacts/firmware.hex
arm-none-eabi-size  build/Debug/cmakef767ing.elf | tee artifacts/size.txt
```

### STM32CubeProgrammer 烧录

| 文件 | 说明 |
|------|------|
| `firmware.hex` | Intel HEX，**自带地址信息**，STM32CubeProgrammer 直接打开即可识别到 `0x08000000` Flash 段 |
| `firmware.elf` | 含完整符号表，STM32CubeProgrammer 可识别入口地址与各 section |
| `firmware.bin` | 裸二进制，**不含地址头**，在 CubeProgrammer 中需手动填写起始地址 `0x08000000` |

CubeProgrammer 操作路径：`Connect to ST-LINK` → `Open file`（选 hex/elf）→ 确认底部显示 `0x08000000` 段 → `Download`。

> `firmware.bin` 长度 12944 字节，对应 Flash 占用 `0x08000000 ~ 0x08003290`。

---

## 持续集成（GitHub Actions）

工作流文件：`.github/workflows/ci.yml`

| 项目 | 配置 |
|------|------|
| 触发条件 | `push` 与 `pull_request` 均触发 |
| 运行环境 | `ubuntu-latest` |
| 权限 | `permissions: contents: read`（最小权限） |
| 工具链 | `carlosperate/arm-none-eabi-gcc-action@v1`，`release: 13.3.Rel1` |
| CMake/Ninja | `lukka/get-cmake@latest` |
| 缓存 | `actions/cache@v4` 缓存 ccache，key 含 OS + 源码 hash |
| 构件 | `actions/upload-artifact@v4`，名称 `stm32f767-hal-artifacts`，保留 7 天 |
| 产物内容 | `firmware.elf` / `firmware.bin` / `firmware.hex` / `size.txt` / `SHA256SUMS.txt` |

在 GitHub 仓库页面进入 **Actions** 页签即可查看运行记录，构件在运行详情页底部 **Artifacts** 区域下载。

---

## RTT 日志调试

主机端脚本通过 OpenOCD 的 RTT TCP 服务器读取通道 0：

```bash
# 终端 1：启动 OpenOCD
openocd -f interface/stlink.cfg -f target/stm32f7x.cfg \
  -c "init; rtt setup 0x20000000 0x10000 {SEGGER RTT}; \
      rtt start; rtt server start 9090 0"

# 终端 2：运行监视器
python tools/rtt_monitor.py --timestamp
```

---

## 许可证

驱动与中间件遵循其各自目录下的 LICENSE 文件（STMicroelectronics BSD-3-Clause、SEGGER MicroBSD）。

## CI trigger test

Validates that the `pull_request` event runs the workflow.
