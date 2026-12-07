# LegendBox 项目进度

> 最后更新：2026-12-07
> 用途：上下文重置后，读这个文件即可接上工作。

---

## 一、项目是什么

**LegendBox** —— 专为 LEGEND 机器（联想启用 Lenovo 之前的品牌）打造的低层 PC 模拟器。

- 基于 **86Box**，GPLv2+
- 前身叫 **PCBox**，2026-12-05 改名
- 上游 86Box 到 Pentium II 左右；PCBox 分支加了 **Pentium III** 和
  **Socket 423/478 的 Pentium 4 (Willamette, 400 MHz–2 GHz)**
- 仓库：<https://github.com/WanliuStudios/LegendBox>（分支 `pcbox`）

## 二、组织与仓库

| 仓库 | 可见性 | 用途 |
| --- | --- | --- |
| `WanliuStudios/LegendBox` | public | 模拟器本体，分支 `pcbox` |
| `WanliuStudios/LegendBox-roms` | public | ROM 集合，66.8 MB，1332 文件，分支 `master` |
| `WanliuStudios/.github` | public | 组织主页 README + banner |
| `WanliuStudios/wanliustudios.github.io` | public | 组织博客 |

**博客**：<https://wanliustudios.github.io/>（GitHub Pages，纯静态，无构建）
**本地博客目录**：`F:\Code\WanliuStudios-blog`

组织形象：`U Ɔ S` 标志（WanliuStudios），品牌素材在 `F:\Code\WanliuStudios-brand`。

## 三、本机环境

| 项 | 值 |
| --- | --- |
| CPU / 内存 | Intel i3-6100U（2 核 4 线程）/ 8 GB |
| 系统 | Windows 10 |
| 构建工具 | MSYS2 `C:\msys64`，mingw64 工具链，Ninja |
| Qt | Qt 5.15.19 static（`C:/msys64/mingw64/qt5-static`）|
| 主仓库 | `F:\Code\PCBox` |
| VM 目录 | `F:\VM\Machines\LegendBox\` |
| BIOS 素材 | `F:\BIOS\`（QDI 系列 + LEGEND 机型）|

### 构建命令

```powershell
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM='MINGW64'
$env:MSYSTEM_PREFIX='C:/msys64/mingw64'

# Release（约 25 分钟）
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
      -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe ^
      -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe
ninja -C build -j4

# Debug（带 GDB stub，约 25 分钟）
cmake -S . -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGDBSTUB=ON ^
      -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe ^
      -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe
ninja -C build-debug -j4
```

产物：`build/src/LegendBox.exe`（Release 约 99 MB）、
`build-debug/src/LegendBox.exe`（Debug 约 174 MB）

**注意**：`build-debug/src/roms` 是指向 `build/src/roms` 的 junction，
只需往 `build/src/roms` 放文件。

## 四、当前能跑的机型

### ✅ `[Intel i845] Legend QDI L-I845Q (PLATINIX-8)`

**第一个能完整 POST 的 LEGEND 品牌机型。**

```
Phoenix - AwardBIOS v6.00PG (C) 1984-2004
QDI PLATINIX-8 V3.0 BIOS V1.7WMS Aug.05,2004
Main Processor : Intel Pentium(R) 4 1.60GHz(100x16.0)
Memory Testing : 262144K OK
Press F1 to continue, DEL to enter SETUP
```

- 机型内部名：`li845q`
- BIOS：`roms/machines/li845q/L-I845Q.BIN`（512 KB，来自 `F:\BIOS\bios.zip`）
- 加载：`bios_load_linear(..., 0x00100000 - 524288, 524288, 0)` —— **完整 512 KB**
- 芯片组：`intel_845_device` + `intel_ich2_device`
- Super I/O：`w83627hf_no_port_92_device`
- Flash：`sst_flash_49lf004_device`（4 Mbit）
- 实现位置：`src/machine/m_at_socket478.c` 的 `machine_at_li845q_init`

### ✅ `[Intel i845] QDI PlatiniX 2`

对照组（**非** LEGEND，纯 QDI 零售 BIOS），同样能跑。

- 机型内部名：`platinix2`
- BIOS：`roms/machines/platinix2/P2_V23.BIN`（256 KB）
- 来源：`F:\BIOS\QDI联想PlatiniX 2主板\P2_V21.0SLCP.zip` 里的 `P2_V2.0SLCP/p2_v20.BIN`
- 加载：`bios_load_linear(..., 0x000c0000, 262144, 0)`

### ❌ `[i810T] Lenovo Kaitian 2080 (Gigabyte GA-6IWMI)`

**真正的 LEGEND 机器，但卡在 POST C5。**

- 机型内部名：`lenovo_kaitian_2080`
- BIOS：`roms/machines/kaitian2080/6iwmi.bin`（512 KB，来自 `F:\BIOS\ga-6iwmi\6iwmi.bin`）
- 内嵌 VGA ROM 已提取：`roms/machines/kaitian2080/6iwmi_vga.bin`
  （48 KB，PCI ID `8086:7121`，来自 BIOS 的 `0x710F0`）
- 现象：POST 卡停在 `C5`（Award BIOS 的 shadow copy 阶段）

## 五、Kaitian 2080 卡 C5 的根因（已确认）

**`src/chipset/intel_810.c` 是从 i815EP 完整移植过来的**（523 行，
结构体都还叫 `intel_815ep_t`），寄存器语义全是 i815 的。

关键差异：

| 芯片组 | PAM 寄存器位置 |
| --- | --- |
| Intel i815EP | `0x59` - `0x5D` |
| **Intel i810 (82810)** | **`0x51`**（Datasheet 确认）|

BIOS 往 `0x51` 写 PAM 时，代码当成了 AGP 控制位（`val & 2`）。

### 试过的三种改法（全部失败）

| 改法 | 结果 |
| --- | --- |
| 不处理 `0x51` | C5 卡死 |
| `0x51` 全映射成 DRAM | C5 卡死 |
| `0x51` 走 `intel_pam_recalc` | 连 POST 都没有 |

**结论：单改 PAM 不够，i810 的 SMRAM、TOM、DRB 语义也和 i815 不同。**

### 修复方案

**按 Intel 82810/82810-DC100 GMCH Datasheet（Order Number 290656-002,
June 1999）重写 `src/chipset/intel_810.c`。**

重点章节：Chapter 3. Configuration Registers
需要对照的寄存器：`0x51 (PAM)`、`0x52 (DRP)`、`0x53 (DRAMT)`、
`0x54-0x57 (DRB)`、`0x58 (FDHC)`、`0x70 (SMRAM)`

工作量估计：2–3 天。

## 六、调试设施（已就绪，可直接用）

### GDB stub

`build-debug` 已用 `-DGDBSTUB=ON` 编译，端口 **12345**。

**重要**：GDB stub 启动后会暂停 CPU 等待连接，不连的话 POST 卡只显示 `---`。

```bash
# 先启动模拟器
LegendBox.exe -P "F:\VM\Machines\LegendBox\LI845Q"
# 再连上去
gdb -batch -ex "set pagination off" -ex "target remote 127.0.0.1:12345" -ex "continue"
```

### POST 卡

配置写在 **`[Other peripherals]`** 段（写 `[General]` 会被忽略）：

```ini
[Other peripherals]
postcard_enabled = 1
```

### PCI 访问日志

`src/chipset/intel_810.c` 顶部有开关：

```c
/* #define ENABLE_INTEL_815EP_LOG 1 */
```

取消注释后重编，日志走 `pclog`（用 `-L <文件>` 指定输出）。
`intel_810t.c` 有类似开关 `ENABLE_INTEL_810T_LOG`，写 `i810t.log`。

### 可跑的 VM 配置

`F:\VM\Machines\LegendBox\LI845Q\legendbox.cfg`：

```ini
[General]
vid_renderer = qt_software

[Machine]
machine = li845q
mem_size = 262144
cpu_family = pentium4w
cpu_speed = 1600000000
cpu_multi = 16.0
cpu_use_dynarec = 1

[Video]
gfxcard = bochs_svga

[Input devices]
keyboard_type = keyboard_at

[Other peripherals]
postcard_enabled = 1
```

## 七、LEGEND BIOS 的 IMD$ 封装

详细分析见仓库里的 `doc/legend-bios-imd-format.md`。

**核心结论**：

1. LEGEND 的 BIOS 前面有约 128 KB 的 `IMD$` OEM 头（含品牌标识）
2. `0x20000` 起是标准 Award 压缩块
3. **必须完整加载 512 KB**，截断会导致 checksum 错误或跑飞
4. `IMD$` 格式本身没问题 —— L-I845Q 证明了这一点

`6iwmi.bin` 的分段地图：

| 偏移 | 内容 |
| --- | --- |
| `0x00000` | `IMD$` 头，`0x070` 处有 `LEGEND Dragon` |
| `0x20000` | Award 压缩块 + 内部名 `6IWMI_L.BIN` |
| `0x6F252` | `Award Decompression Bios =` |
| `0x7E000` | Award BootBlock |
| `0x7FFF0` | `JMP FAR F000:E05B` |

## 八、代码改动清单

### 已提交

| 提交 | 内容 |
| --- | --- |
| `fbcbe2896` | L-I845Q 机型 + README 用量记录 |
| `6a9996b06` | LEGEND BIOS 结构分析文档 + 芯片组调试记录 |
| `79c303724` | i810T 芯片组 + 开天 2080 机型 |
| `94fa7c782` | PCBox → LegendBox 全仓库改名 |

### 当前工作区

**干净**，无未提交改动。

### 关键文件

| 文件 | 说明 |
| --- | --- |
| `src/machine/m_at_socket478.c` | `machine_at_li845q_init`（新机型）+ `machine_at_platinix2_init` |
| `src/machine/m_at_socket370.c` | `machine_lenovo_kaitian_2080_init`（卡 C5 的那个）|
| `src/machine/machine_table.c` | 机型注册表 |
| `src/chipset/intel_810.c` | i815EP 移植版（**需要重写**）|
| `src/chipset/intel_810t.c` | 早期精简版（未完成）|
| `doc/legend-bios-imd-format.md` | BIOS 结构分析 |

## 九、下次开工建议

### 优先级 1：重写 i810 芯片组

1. 下载 Intel 82810 GMCH Datasheet（Order 290656-002）
2. 按 Chapter 3 逐寄存器对照，重写 `intel_810.c`
3. 用 POST 卡 + PCI 日志验证，目标是让 Kaitian 2080 过 C5

### 优先级 2：补充 LEGEND 机型

`F:\BIOS` 里还有这些 QDI 系列 BIOS 没试（都**不带** LEGEND 签名）：

- PlatiniX 1 / 2E、BrillianX III、Superb 4V (S4V)
- P6 440LX LegenX V、Advance 10E/10B/10F、BA 1 / BA 1GV
- KD7 / KD7E333、SX2EP

**注意**：`l-i845q.bin` 是 `Legend QDI.PLATINIX-8`，
而 `P6 440LX LegenX V` 的 `L5_v20sl.zip` 可能也带 LEGEND 签名，
值得扫一下。

### 优先级 3：博客维护

博客在 `F:\Code\WanliuStudios-blog`，纯静态 HTML。
加文章：复制 `posts/` 里的模板 → 改内容 → 在 `index.html` 的 `#posts` 区块加链接 → 推送。

## 十、用量记录

| 日期 | 轮次 | token | 积分消耗 | 主要内容 |
| --- | --- | --- | --- | --- |
| 2026-12-05 | ~30 | — | — | 改名、ROM 仓库、组织形象 |
| 2026-12-06 | 73 | 376M | 2756 | i810 分析、GDB、P4 跑通、L-I845Q |
| 2026-12-07 | ~10 | — | — | 博客上线、ROM 公开、第三篇文章 |

## 十一、注意事项

1. **SSH 走 443**：`~/.ssh/config` 里配了 `github.com` → `ssh.github.com:443`，
   密钥 `~/.ssh/id_ed25519_legendbox`
2. **22 端口被封**，不能用标准 SSH
3. **HTTPS 直连 GitHub 不稳**（经常 `Connection reset`），推送走 SSH
4. **构建很吃 CPU**：i3-6100U 4 线程跑满，`-j4` 时内存峰值约 1.3 GB
5. **改 `machine.h` 会触发全量重编**（约 350 个文件，8 分钟）
6. **浏览器操作 GitHub 设置页不稳定**：`Change visibility` 的多层弹窗
   点到最后一步经常导致页面崩溃，必要时手动点
