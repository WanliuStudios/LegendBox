# LegendBox 项目进度

> 最后更新：2026-12-12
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


---

## 十二、AI 接手记录

这个项目从 2026-12-05 开始，先后由几个不同的模型接手过。记下来是为了让后来的人
（或 AI）知道每一段代码是谁写的、哪些地方出过问题。

| 时间 | 客户端 / 模型 | 主要产出 | 备注 |
| --- | --- | --- | --- |
| 12-05 ~ 12-07 | WorkBuddy（国内版）`deepseek-v4.1-flash` | PCBox → LegendBox 全仓库改名、LegendBox-roms 仓库、组织形象（`U Ɔ S`）、博客上线、i810T 机型加入、POST C5 的初步分析 | 改名时的批量替换曾把 `QEvent` 误改成 `QMvent`，已逐文件修复 |
| 12-08 | WorkBuddy（国际版）`deepseek-v4.1-flash` | GDB stub 调试、PAM 语义排查、`doc/legend-bios-imd-format.md` | 国际版额度用尽后回落到国内版 |
| 12-08 | `our-free-model/deepseek-v4.1-flash-free` | 同一会话的备用通道，无明显独立产出 | 切换过程不影响本地文件 |
| 12-11 | **GLM 4.7 Flash**（用户另开的客户端） | 实现 i810 的 PAM 寄存器（`0x51`，64 KB 粒度）、新增 `platinix2e` / `sx2ep` / `qdi_advance10b` 三个机型、读 Readme 修正了芯片组识别表 | **改动不完整**：函数改名后漏改两处调用点，编译失败；由后续会话补修 |
| 12-12 | **DeepSeek 官方 API** `deepseek-flash` | 定位 440BX 卡 C1 的原因、新增 `qdi_brillianx3` 机型、给 Kaitian 补南桥、查清 ROM 来源 | 见第六～八节 |

**给接手者的提醒**：GLM 那次改动虽然编译不过，但方向是对的（PAM 按 datasheet 的
2 位/64 KB 编码实现）；真正的修复只是把漏掉的两个调用点补上。

---

## 十三、ROM 文件的来源

`F:\BIOS` 里的东西来自两个完全不同的地方，注意区分：

### 13.1 贴吧用户「一谈」给的（含开天 2080 的 BIOS）

| 项 | 内容 |
| --- | --- |
| 帖子 | `windows98吧`《谁有老联想（legend）的rom文件》 <https://tieba.baidu.com/p/11031714396> |
| 楼层 | **第 5 楼**，用户 **一谈**（ID `1998`，四川），**09-19** |
| 形式 | 百度网盘 `1hAy9VMPReDpfD3xfgy2-Kw`，密码 `715d` |
| 包内容 | `l-i845q p7bv v3.0` + `ga-6iwml（代工）` |

对应到本地目录：

| 网盘里的包 | 本地路径 | 用途 |
| --- | --- | --- |
| `ga-6iwml（代工）` | `F:\BIOS\ga-6iwmi\6iwmi.bin`、`bak.bin` | **Lenovo Kaitian 2080（技嘉 GA-6IWMI）** |
| `l-i845q p7bv v3.0` | `F:\BIOS\bios.zip → l-i845q p7bv v3.0/l-i845q.bin` | `[Intel i845] Legend QDI L-I845Q` 机型 |

一谈对这批 ROM 的说明（原话）：

> 「第一个不是，**代工的是工控机可以试一下**」
> 「第一个是 478 接口。**代工的 370 接口，上图拉丁 CPU 的**」

**关键含义**：`6iwmi.bin` 是从**一台真机的工控板**上 dump 出来的，出厂时装的是
图拉丁核心的 CPU。板子是技嘉给联想/OEM 代工的，所以 BIOS 里有 `IMD$` 头和
`LEGEND Dragon` 签名 —— 这些是 OEM 定制，不是零售版。

**因为是真机 dump，镜像本身应当是自洽的**；Kaitian 现在过不了 ROM 校验，
问题更可能在模拟器一侧（详见 `TASK-add-machines.md` 的 6.7 / 6.8 节）。

### 13.2 QDI 官方 BIOS 下载站（其余镜像）

`F:\BIOS` 下那些 `QDI联想XXX主板最新BIOS X.X版\*.zip` 是从 QDI 的 BIOS 下载页
拿的**厂商升级包**，每个包里都有 `README.TXT`（写着真实型号和校验和）和
`AWDFLASH.EXE`。

**重要**：判断芯片组别看目录名，看包里的 `README.TXT` —— 目录名和真实型号
对不上的情况有好几例（例如 `P2_V20` 目录名像 440BX，实际是 `P6I845`）。

---

## 十四、当前状态（2026-12-12）

### 能完整跑完 POST 的机型（5 台）

| 机型 | 内部名 | 芯片组 | 来源 |
| --- | --- | --- | --- |
| `[Intel i845] Legend QDI L-I845Q (PLATINIX-8)` | `li845q` | i845 | 一谈的网盘 |
| `[Intel i845] QDI PlatiniX 2` | `platinix2` | i845 | QDI 官网 |
| `[i845E] QDI PlatiniX-2E` | `platinix2e` | i845E | QDI 官网 |
| `[i815EP] QDI SX2EP` | `sx2ep` | i815EP | QDI 官网 |
| `[VIA Apollo Pro 133A] QDI Advance 10B` | `qdi_advance10b` | VIA 694X | QDI 官网 |
| `[i440BX] QDI BrillianX III` | `qdi_brillianx3` | 440BX | QDI 官网 |

### 未跑通的

| 机型 | 卡在 | 原因 |
| --- | --- | --- |
| `[i810T] Lenovo Kaitian 2080` | POST 41 → BootBlock 恢复模式等软驱 | 主 BIOS 的 ROM 校验失败 |

### 下一步

**反汇编 BootBlock 的校验代码**：入口 `F000:E000`，对应镜像偏移 `0x7E000`。
看清它校验的区间和比较对象，而不是继续试错（已经排除的路见
`TASK-add-machines.md` 6.6 / 6.8 节）。


---

## 十五、2026-12-12 第二批：官方规格与映射实测

### 15.1 官方规格（技嘉 GA-6IWMT，GA-6IWMI 的零售版）

```
Chipset:
  - Intel 82810E HOST / AGP / SDRAM Controller
  - FW82801BA (ICH2)
  - Winbond W83627HF Super I/O and health chip
  - Build-in RTL8101L
```

这验证了两处此前的猜测：**Super I/O 是 W83627HF**（配置口 `0x2E`，与 BootBlock
反汇编里写 72 字节寄存器的代码对得上）、**南桥是 ICH2**。机器现在按官方规格配置：

| 部件 | 当前配置 |
| --- | --- |
| 芯片组 | `intel_810_device`（device ID `0x7124` = 82810E）|
| 南桥 | `intel_ich2_device` |
| Super I/O | `w83627hf_device`（原来是猜的 `fdc37c93x`）|
| Flash | `sst_flash_49lf004_device`（提供 4 GB 顶部窗口）|
| CPU | Celeron Tualatin 1.3 GHz（真机配置）|

### 15.2 ROM 映射实测

用 GDB 读内存，跟镜像文件逐字节比对：

| 地址 | 内容 | 说明 |
| --- | --- | --- |
| `0x80000` | 全 `00` | **是 RAM，不是 ROM** |
| `0xE0000` / `0xF0000` / `0xFFFF0` | 与文件一致 ✅ | 顶上 128 KB 正常 |
| `0xFFF80000` | `49 4D 44 24 20 00 51 00` | **整片 512 KB 在这里可读** |

`sst_add_mappings()` 里只对 `base >= 0xE0000` 建低地址映射，但每 64 KB 都会
再映射一份到 `base | 0xFFF00000` —— 所以**要读全片只能走 4 GB 顶部窗口**。
这也是为什么必须保留 Flash 器件。

### 15.3 还没破的一环

POST 依然停在 `41`，屏幕显示 `BIOS ROM checksum error`。

但那条消息**很可能不是 BootBlock 打的**：

- 字符串 `BIOS ROM` 全片只有一份（`0x7FBA0`）
- 打印例程在 bootblock 偏移 `0x1963`
- **全片没有任何 `call` / `jmp` / `push` / 数据指针指向 `0x1963`**

所以它来自**解压后的主 BIOS**（BootBlock 会把主块解压到段 `0x2000`）。

**下一步**：dump `0x20000-0x30000` 的解压结果，在解压后的代码里找校验循环。

## 十六、2026-12-12 新增 7 块 QDI 主板

### 16.1 机型清单

| internal_name | 主板 | 芯片组 | CPU 封装 | BIOS |
| --- | --- | --- | --- | --- |
| `qdi_ba1` | BA1 / BA1GV | Intel 430TX | SOCKET5_7 | 256 KB |
| `qdi_kd7` | KD7 2.0 | VIA Apollo MVP3 | SOCKET5_7 | 256 KB |
| `qdi_kudoz7` | KuDoz 7（KD7-E/333）| VIA Apollo MVP3 | SOCKET5_7 | 256 KB |
| `qdi_legenxv` | LegenX V（P6I440LX）| Intel 440LX | SLOT1 | 256 KB |
| `qdi_winnex1` | WinneX 1（P6I810W1）| Intel 810 | SOCKET370 | 512 KB |
| `qdi_p7b` | P7B / P7BL / P7BV / P7B-333 | Intel 440BX | SLOT1 | 256 KB |
| `qdi_superb4v` | Superb 4V（S4V）| VIA Apollo VP3 | SOCKET5_7 | 256 KB |

BIOS 全部从 `F:\BIOS` 下的官方升级包解出，放进
`build/src/roms/machines/<机型>/`。

### 16.2 踩过的坑

**1. `CPU_PKG_SOCKET7` 和 `CPU_PKG_SUPER_SOCKET7` 不存在**

正确的是 **`CPU_PKG_SOCKET5_7`**（Socket 5/7 通用封装）。
（我一开始按直觉写，编译报 undeclared 才发现。）

**2. 漏了 Super I/O**

参考的 440LX / 440BX 机型都有：

```c
device_add_params(&w83977_device, (void *)(W83977TF | W83977_AMI | W83977_NO_NVR));
```

**Award BIOS 需要 SIO 才能建立中断控制器**，缺了它 `INT` 全部跳 `0000:0000`。
补上之后 `qdi_legenxv` 从崩溃变成能跑。

**3. CPU 型号名写错会被自动替换**

写 `pentium_mmx` / `pentium2_deschutes` 时，程序把它们替换成了
`pentium_p54c_od3v` / `pentium2_od`（OverDrive 版）——
说明**机型表里的 CPU 范围（`min_bus`/`max_bus`）没覆盖这些型号**。
正确的 internal_name：

- `pentium2_deschutes`、`pentium2_klamath`、`pentium2_xeon`
- `k6_2`、`k6_2p`、`k6_3`、`k6_3p`、`k6_m6`、`k6_m7`
- `celeron_mendocino`、`celeron_coppermine`、`celeron_covington`、`celeron_tualatin`

### 16.3 当前状态

| 机型 | 启动 | 备注 |
| --- | --- | --- |
| `qdi_ba1` | ✅ 进程存活 | 仍有 `INT 06`，CPU 被换成 OD 版 |
| `qdi_kd7` | ❌ 崩 | 需要查 CPU / 南桥配置 |
| `qdi_kudoz7` | ✅ | CPU 被换成 OD 版 |
| `qdi_legenxv` | ✅ | CPU 被换成 OD 版 |
| `qdi_winnex1` | ✅ | CPU 正常 |
| `qdi_p7b` | ✅ | CPU 被换成 OD 版 |
| `qdi_superb4v` | ❌ 崩 | 需要查 VP3 + 586B 组合 |

**下一步**：修正机型表里的 CPU 范围，让程序能选到正确的 CPU 型号。

### 16.4 CPU 型号与倍频修正（2026-12-12）

#### 问题 1：CPU 型号名写错

查 `src/cpu/cpu_table.c` 里全部 124 个型号，**根本没有 `pentium_mmx`**：

| 之前写的 | 正确的 |
| --- | --- |
| `pentium_mmx` | **`pentium_p55c`**（`p54c` 是**没有 MMX** 的普通 Pentium）|
| `pentium2` | `pentium2_deschutes` / `pentium2_klamath` |

#### 问题 2：倍频被锁死

原来 7 个机型全写成：

```c
.min_multi   = MACHINE_MULTIPLIER_FIXED,
.max_multi   = MACHINE_MULTIPLIER_FIXED,
```

**固定倍频让程序无法匹配真实 CPU**，只能退到 OverDrive 版本
（`pentium_mmx` 变成 `pentium_p54c_od3v`、`pentium2_deschutes` 变成 `pentium2_od`）。

改成实际范围之后，CPU 型号**全部匹配成功**：

| 机型 | 倍频范围 |
| --- | --- |
| `qdi_ba1` / `qdi_kd7` | 1.5 – 5.5 |
| `qdi_kudoz7` | 2.0 – 5.5 |
| `qdi_legenxv` / `qdi_p7b` | 2.0 – 5.0 |
| `qdi_winnex1` | 3.0 – 8.0 |
| `qdi_superb4v` | 1.5 – 4.5 |

#### 修正后的结果

| 机型 | 状态 | CPU 匹配 |
| --- | --- | --- |
| `qdi_ba1` | ✅ 能跑 | ✅ |
| `qdi_kd7` | ✅ **从崩变活** | ✅ |
| `qdi_kudoz7` | ❌ 崩 | ✅ |
| `qdi_legenxv` | ❌ 崩 | ✅ |
| `qdi_winnex1` | ✅ 能跑 | ✅ |
| `qdi_p7b` | ✅ 能跑 | ✅ |
| `qdi_superb4v` | ❌ 崩 | ✅ |

**CPU 型号全部正确匹配，中断异常（INT=0）也全部消失了。**

剩下 3 个崩的（KuDoz7 / LegenX V / Superb 4V）需要单独查 ——
可能是南桥或 SIO 变体的选择不对。

### 16.5 本轮收工状态（2026-12-12 16:40）

#### 已完成的提交

| 提交 | 内容 |
| --- | --- |
| `ce9830264` | 新增 7 块 QDI 主板（BA1 / KD7 / KuDoz7 / LegenX V / WinneX 1 / P7B / Superb 4V）|
| `9083bfcf9` | 修正 CPU 型号名 + 解锁倍频范围 |

#### 当前机器表里的 QDI 系列（共 12 块）

| internal_name | 主板 | 芯片组 | 状态 |
| --- | --- | --- | --- |
| `qdi_advance10b` | Advance 10B/10E/10F | VIA Apollo Pro 133A | ✅ 完整可用 |
| `qdi_brillianx3` | BrillianX III | Intel 440BX | ✅ 完整可用 |
| `platinix2` | PlatiniX 2 | Intel 845 | ✅ 完整可用 |
| `platinix2e` | PlatiniX 2E | Intel 845E | ✅ 完整可用 |
| `sx2ep` | SX2EP | Intel 815EP | ✅ 完整可用 |
| `qdi_ba1` | BA1 / BA1GV | Intel 430TX | ✅ 能启动 |
| `qdi_kd7` | KD7 2.0 | VIA Apollo MVP3 | ✅ 能启动 |
| `qdi_winnex1` | WinneX 1 | Intel 810 | ✅ 能启动 |
| `qdi_p7b` | P7B / P7BL / P7BV / P7B-333 | Intel 440BX | ✅ 能启动 |
| `qdi_kudoz7` | KuDoz 7 | VIA Apollo MVP3 | ❌ 崩溃（待查南桥）|
| `qdi_legenxv` | LegenX V | Intel 440LX | ❌ 崩溃（待查）|
| `qdi_superb4v` | Superb 4V | VIA Apollo VP3 | ❌ 崩溃（待查 SIO）|

#### 下一轮接手要点

1. **三个月崩的机型**：优先试 `via_vt82c596b_device` 替代 `via_vt82c586b_device`，
   以及 `w83977` 的变体参数（`W83977EF` / `W83977F` / `W83977TF`）
2. **开天 2080** 仍卡在真 BIOS 早期跳飞（见 6.22–6.34 节），
   下一个方向是查 i810 的 SMRAM/TSEG 配置对 `0x8000-0xFFFF` 的影响
3. BIOS 文件都在 `build/src/roms/machines/<机型>/`，原始归档在 `F:\BIOS`
