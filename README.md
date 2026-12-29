LegendBox
=========

LegendBox 是一个低层的 LEGEND 电脑模拟器（low-level emulator），用来在你的现代
PC 上原样重现 LEGEND 品牌的机器 —— 也就是联想在启用 “Lenovo” 这个名字之前所使用的
品牌（Legend，中文名“联想”）。它基于 [86Box](https://github.com/86Box/86Box) 开发。

本项目的源码托管在 <https://github.com/WanliuStudios/LegendBox>。

本项目遵循 **GPLv2 或更高版本** 发布，详见 `COPYING`。

项目定位
--------

LegendBox 只为一件事而做：**把 LEGEND 机器本身模拟得足够准确**。

* 忠实还原 LEGEND 机型的总线、芯片组、BIOS 与固件行为，而不是把它们当成通用
  “PC 兼容机” 来凑合；
* 在 86Box 的低层模拟核心之上，专注于 LEGEND 相关的板卡、外设与时序；
* 机器选择界面中的 LEGEND 机型带有对应的整机图标，便于一眼识别。

当前 LEGEND 相关支持
--------------------

* **[Intel i810T]** 联想开天 2080（Gigabyte GA-6IWMI）—— 第一号机型，
  基于 86Box 的 Socket 370 / i810T 路径实现。

> 说明：模拟机型的 ROM / BIOS 镜像不随源码分发。请自备对应机器的 ROM，
> 并按 ROM 目录结构放入 `roms/` 后运行。

构建（Windows / MSYS2）
-----------------------

本机环境为 MSYS2（`C:\msys64`），使用 mingw64 工具链 + Ninja：

```powershell
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM='MINGW64'
$env:MSYSTEM_PREFIX='C:/msys64/mingw64'

# 配置（Qt 5 static 位于 C:/msys64/mingw64/qt5-static，CMake 会自动探测）

> **接手这个项目的 AI / 新加入的人：**
> 
> - **[HANDOFF.md](HANDOFF.md)** —— 给下一个 AI 的接手书（一页纸）
> - **[CHEATSHEET.md](CHEATSHEET.md)** —— 一页纸速查（赶时间看这个）
> - **[QUICKSTART.md](QUICKSTART.md)** —— 上手指南（编译、坑、加机型流程）
> - **[PROGRESS.md](PROGRESS.md)** —— 开发进度（最新在最下面）
> - **[TASK-add-machines.md](TASK-add-machines.md)** —— 技术细节汇编

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
      -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe ^
      -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe

# 编译
ninja -C build
```

生成的可执行文件为 `build\src\LegendBox.exe`。

由于 i3-6100U（2 核 4 线程）与 8 GB 内存的限制，建议使用 `-j4` 以及
`-DCMAKE_BUILD_TYPE=Release`；调试版（Debug）体积会超过 150 MB，链接较慢。

平台与许可
----------

* 许可证：GPLv2 或更高版本（见 [COPYING](COPYING)）。
* 本项目基于 86Box，保留其全部版权与作者署名，见各源文件头部以及 [AUTHORS](AUTHORS)。
* 编译与运行所需的第三方库（Qt、SDL、FluidSynth、Munt、Ghostscript 等）
  分别遵循各自的许可证。

致谢
----

* [86Box](https://github.com/86Box/86Box) —— 整个模拟核心与大量设备实现。
* 86Box 的机器资料文档（The 86Box Machine Documentations），是 LEGEND 机型
  重现工作的基础参考。


开发过程与用量记录
------------------

本项目自 2026-12-05 起，在本机（Intel i3-6100U / 8 GB RAM / 256 GB SSD + 500 GB HDD，
Windows 10，MSYS2 + mingw64 + Ninja）上由 AI 辅助完成。以下是开发过程的累计记录。

### 2026-12-06 会话（LEGEND BIOS 与芯片组）

累计用量（元数据来自 DSH 客户端与 WorkBuddy 网关卡）：

| 指标 | 数值 |
| --- | --- |
| 会话轮次 | 73 轮 |
| 工具步数 | 1069 步 |
| `token` 累计 | **376M tok**（缓存命中 90%）|
| 上下文占用 | 68% |
| 积分消耗 | 4500 → 1744，**累计 2756 分** |

本次会话完成的工作：

* 从 `6iwmi.bin` 中提取出内嵌的 Intel VGA ROM（`8086:7121`，48 KB），
  存放在 `roms/machines/kaitian2080/6iwmi_vga.bin`。
* 摸清 LEGEND OEM BIOS 的 `IMD$` 封装结构（见
  [`doc/legend-bios-imd-format.md`](doc/legend-bios-imd-format.md)）：
  `0x000` 为 OEM 头（含 `LEGEND Dragon` 签名），`0x20000` 起为标准 Award
  压缩块，`0x7E000` 为 BootBlock。
* 启用 GDB stub（`-DGDBSTUB=ON`，端口 12345）、POST 卡与 PCI 访问日志，
  组成一套可复用的调试设施。
* **新增机型 `[Intel i845] Legend QDI L-I845Q (PLATINIX-8)`**，
  这是第一个能正常 POST 的 LEGEND 品牌机型（完整 512 KB BIOS 加载，
  P4 1.60 GHz，256 MB RAM）。
* 定位 `[i810T] Lenovo Kaitian 2080` 卡在 POST C5 的原因：
  `src/chipset/intel_810.c` 是 i815EP 的移植，其 PAM 位于 `0x59-0x5D`，
  而真正的 i810 GMCH 把 PAM 放在 `0x51`，两者寄存器语义不兼容。
  修复需要按 Intel 82810 Datasheet（Order 290656-002）重写该芯片组。

### 已知限制

* `[i810T] Lenovo Kaitian 2080` 目前仍停在 POST C5，等待芯片组重写。
* `l-i845q` 机型尚未接入 SPD 参数校验，内存容量暂按 256 MB 固定。
