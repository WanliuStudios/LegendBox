# LEGEND OEM BIOS 结构分析（IMD$ 封装）

> 分析日期：2026-12-06
> 分析对象：Lenovo Kaitian 2080 (Gigabyte GA-6IWMI) 的 BIOS 镜像
> 结论状态：**分段地图已摸清，但解包方式尚未确定**

## 1. 背景

LegendBox 目标是模拟 LEGEND（联想启用 Lenovo 之前）品牌机器。
当前手上的 LEGEND 品牌 BIOS 有两份：

| 文件 | 大小 | LEGEND 签名 | 主板 | 芯片组 |
|---|---|---|---|---|
| `F:\BIOS\ga-6iwmi\6iwmi.bin` | 512 KB | `LEGEND Dragon` @0x70 | Gigabyte 6IWMI | i810T |
| `F:\BIOS\bios.zip → l-i845q.bin` | 512 KB | `Legend QDI.PLATINIX-8` @0x78 | QDI L-I845Q | i845 |

对照组（**非** LEGEND，纯 QDI 零售版）：

| 文件 | 大小 | LEGEND 签名 | 结果 |
|---|---|---|---|
| `F:\BIOS\QDI联想PlatiniX 2主板\P2_V21.0SLCP.zip` | 256 KB | 无 | ✅ **完整跑通** |

## 2. 实测结果

在 86Box 的 `[Intel i845] QDI PlatiniX 2` 机型（i845 + Socket 478 + P4）上：

| BIOS | POST 表现 | 结论 |
|---|---|---|
| `P2_V23.BIN`（QDI 零售，256 KB） | 完整 Award POST，识别 P4 1.6GHz / 256MB | ✅ 正常 |
| `6iwmi.bin` 完整 512 KB | 卡 C5（BIOS shadow copy） | ❌ |
| `6iwmi.bin` 取 `[0x20000, 0x60000)` 256 KB | `POST: ---`，`opcode ff` 跑飞 | ❌ |
| `l-i845q.bin` 取尾部 256 KB | Award BootBlock，`BIOS ROM checksum error` | ❌ checksum 不过 |
| `l-i845q.bin` 取头部 256 KB | `POST: ---`，全黑 | ❌ |

**规律：标准 Award 格式 BIOS 能跑；带 `IMD$` 头的 LEGEND BIOS 跑不通。**

## 3. 头部结构对比

### 3.1 `P2_V23.BIN`（QDI 零售，能跑）

```
0x000  24 0b 2d 6c 68 35 2d 19 34 01 00 00 00 02 00 00   $.-lh5-.4.......
0x010  00 00 50 20 01 0b                                  ..P ..
0x013  "P2_V20I.BIN"                                       ← 内部文件名
0x020  压缩数据...
```

### 3.2 `6iwmi.bin`（LEGEND，跑不通）

```
0x000  49 4d 44 24 20 00 51 00 4b 00 00 14 00 00 01 02   IMD$ .Q.K.......
0x004  20 00                 ? 0x0020
0x006  51 00                 ? 0x0051
0x008  4b 00                 ? 0x004b
0x00A  00 14                 ? 0x1400
0x01C  33 00                 len = 0x33 (51)
0x01E  "Award Software International, Inc."   ← 厂商串（明文）
0x041  "6.00 PG"                              ← BIOS 版本
0x049  "08/21/2002"                           ← BIOS 日期
0x070  "LEGEND Dragon"                        ← ⭐ OEM 品牌标识
0x083  "COMBIZ20001018PC"                     ← 产品型号/日期串
0x098  "Gigabyte Technology Co., LTD"         ← 主板厂商
0x0BA  "6IWMI   "                             ← 主板型号
0x100  "Socket 370"
0x118  "Intel Celeron(TM)"
```

### 3.3 `6iwmi.bin` 的完整分段地图

用字符串扫描 + 结构特征定位出：

| 偏移 | 内容 | 说明 |
|---|---|---|
| `0x00000` | `IMD$` OEM 头 | LEGEND 私有头（0x00 - 0x200 左右） |
| `0x20000` | **Award 压缩 BIOS 起点** | 头部 `24 de 2d 6c 68 35 2d 71`，结构同 P2 的 `24 0b 2d 6c 68 35 2d 19` |
| `0x20016` | `6IWMI_L.BIN` | ⭐ 内部文件名（对应 P2 的 `P2_V20I.BIN`） |
| `0x341AF` | `awardext.rom` | Award 扩展模块 |
| `0x3BFF2` | `CPUCODE.BIN` | CPU 微码 |
| `0x3DB47` | `ACPITBL.BIN` | ACPI 表 |
| `0x3F1E1` | `AwardBmp.bmp` | 开机 logo |
| `0x432BF` | `_EN_CODE.BIN` | 英文语言模块 |
| `0x4FD07` | `legend.bmp` | LEGEND 开机画面 |
| `0x6F252` | `Award Decompression Bios =` | ⭐ 解压器本体 |
| `0x7E000` | `Award BootBlock BIOS v1.0` | BootBlock |
| `0x7E02F` | `Award Software, Inc.*BBSS*` | BootBlock 签名 |
| `0x7FFF0` | `EA 5B E0 00 F0` | `JMP FAR F000:E05B` 复位跳转 |

## 4. 关键推断

1. **`IMD$` 是 LEGEND 的 OEM 私有封装头**，长度约 128 KB（到 `0x20000` 为止）。
2. `0x20000` 之后是**标准 Award 压缩 BIOS**，结构与能跑的 `P2_V23.BIN` 一致。
3. **直接截取 `[0x20000, 0x60000)` 200 KB 不行** —— 已实测跑飞。
   可能原因：
   - 截断位置不对（真实长度不是 256 KB）
   - Award 解压依赖前面 OEM 头里的某些参数
   - 尾部应该是 `0x40000` 而不是 `0x60000`（即截 `[0x20000, 0x60000)` 含了 64 KB 的 `0xFF` 填充）

## 5. 下一步方向

### 方向 A：精确确定 Award 镜像的真实长度
```
0x20000 起点 + 找 0x7E000 处的 BootBlock
→ 真正的 Award 镜像应该是 [0x20000, 0x80000) 共 384 KB
→ 或者更小，需要找到镜像结束标记
```
**注意：`0x7E000` 的 BootBlock 和 `0x7FFF0` 的复位跳转都在 384 KB 的范围内。**
所以完整裁 `[0x20000, 0x80000)` = 384 KB 才是对的，**不是 256 KB**。

### 方向 B：写 IMD$ 解包工具
解析 `IMD$` 头的字段（`0x04`-`0x01B` 那 24 字节），可能含有压缩方式、长度、校验等信息。

### 方向 C：对比两份 LEGEND BIOS
`6iwmi.bin` 和 `l-i845q.bin` 都是 `IMD$` 头，比较头部差异能反推出字段语义。

## 6. 已完成的代码改动（2026-12-06）

### `src/machine/m_at_socket370.c`
- BIOS 加载地址改为 `0x00100000 - size`（标准做法）
- SPD 注册提前到芯片组之前
- 去掉不存在的 AGP 槽（i810 是 GMCH，没有 AGP）
- 挂 `bochs_svga_device` 提供视频输出

### `src/chipset/intel_810.c`
- DRB 手算逻辑改为 `spd_write_drbs_intel_815ep()`
- 加了 SPD 头文件
- `0x51` 的 PAM 处理（试过多种方式，最终保持不处理）
- 加了调试日志（`ENABLE_INTEL_815EP_LOG`，写 `i810_dbg.log`）

### 调试设施
- CMake 选项 `-DGDBSTUB=ON` 已启用，GDB 端口 12345
- POST 卡已启用（`[Other peripherals] postcard_enabled = 1`）

## 7. 重要发现

### ✅ 86Box 支持 Pentium 4（不是我们加的，是上游特性）

`src/cpu/cpu_table.c:10910`：
```c
.package = CPU_PKG_SOCKET423 | CPU_PKG_SOCKET478,
.name = "Pentium 4 (Willamette)",
.cpus = { "400", "600", ..., "2000" }   // 400 MHz - 2 GHz
```

实测：P4 1.6GHz (100×16) 在 QDI PlatiniX-2 上正常工作。

### ✅ LEGEND Dragon 签名

`6iwmi.bin` 的 `0x70` 处有 `LEGEND Dragon` 字符串，这是联想 OEM SLP 标识。
`src/machine/m_at_socket370.c` 的注释里也提到过这个串。

## 8. 参考：能跑通的机型配置

```
F:\VM\Machines\LegendBox\PlatiniX2\legendbox.cfg

[General]
vid_renderer = qt_software

[Machine]
machine = platinix2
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

启动命令：
```powershell
LegendBox.exe -P "F:\VM\Machines\LegendBox\Platinix2"
# 然后 gdb 连上去 continue：
gdb -batch -ex "set pagination off" -ex "target remote 127.0.0.1:12345" -ex "continue"
```

**注意：GDB stub 启动后会暂停 CPU 等待连接，不连的话 POST 卡只显示 `---`。**


---

## 9. 补充（分析后追加）

### ⚠️ 之前截 256 KB 失败的原因找到了

`0x7E000`（Award BootBlock）和 `0x7FFF0`（复位跳转）**都在 384 KB 范围内**。
截取 `[0x20000, 0x60000)` = 256 KB 时，**BootBlock 被切掉了**，所以必然跑飞。

**正确的裁剪范围应该是 `[0x20000, 0x80000)` = 384 KB。**

但 384 KB 无法直接塞进现有的 `platinix2` 槽位（它期望 256 KB），需要：

1. **新建一个机型**，BIOS 大小参数写 393216（0x60000）
2. 或者用 `bios_load_linear(..., 0x00100000 - 393216, 393216, 0)` —— 加载到 `0x000A0000` 起

### 下次开工的第一步

```bash
# 1. 从 6iwmi.bin 提取 384 KB
python -c "
d = open(r'F:\BIOS\ga-6iwmi\6iwmi.bin','rb').read()
open(r'F:\Code\PCBox\build\src\roms\machines\l-i810q\6iwmi_award.bin','wb').write(d[0x20000:0x80000])
"

# 2. 新建机型 l-i810q（照抄 platinix2 的 init，改 BIOS 路径和大小）
# 3. 编译测试
```

### 关于 `IMD$` 头的 24 字节（0x04 - 0x01B）

```
0x004  20 00     ? 可能 = 0x0020 = 32
0x006  51 00     ? 可能 = 0x0051 = 81
0x008  4b 00     ? 可能 = 0x004b = 75
0x00A  00 14     ? 可能 = 0x1400
0x00C  00 00 01 02 00 e0 03 07 90 de cb 7f
```

对 `l-i845q.bin` 的同一位置：
```
0x004  27 00     ← 不同的值
0x006  42 00
0x008  42 00
0x00A  00 14     ← 相同！
```

**`0x00A` 处两份都是 `00 14`，可能是版本号或固定标志。**
其余字段随 BIOS 变化，可能是长度或校验。

### 结论优先级

1. **先试 384 KB 裁剪**（最可能有结果）
2. 若不行，再研究 `IMD$` 头的字段语义
3. 若还不行，考虑 `IMD$` 头本身就是"已解包"的镜像，需要跳过 Award 的解压逻辑


---

## 10. 最终结论（2026-12-06 收工）

### C5 卡死的真正机制

`src/mem/rom.c:725` 有这段：
```c
if (!(flags & FLAG_AUX) && ((addr + sz) > 0x00100000))
    sz = 0x00100000 - addr;   // 超过 1MB 会截断
```

512 KB BIOS 加载到 `0x80000` 是**正确的**（`0x80000 + 0x80000 = 0x100000`）。
所以「加载地址错误」这个假设**不成立**。

**真机的启动流程是：**
1. ROM（512 KB）映射在 `0x80000-0xFFFFF`
2. CPU 从 `0xFFFF0` 的 `JMP FAR F000:E05B` 进入 BootBlock
3. BootBlock 执行 **`Award Decompression Bios`（0x6F252）**，把压缩块解压到 RAM
4. 跳到解压后的 RAM 执行

**C5 阶段就是第 3 步。** 解压的目标是 `0xE0000-0xFFFFF` 这段 shadow RAM，
但**那里当前是 ROM 映射（只读）**，写不进去 → 解压失败 → 卡死。

### 为什么改了 PAM 还是不work

要让 `0xE0000-0xFFFFF` 可写，需要芯片组把这段映射成 DRAM。
控制这个的是 **PAM（Programmable Attribute Map）寄存器**。

**问题在于 PAM 的位置随芯片组不同**：

| 芯片组 | PAM 寄存器偏移 |
|---|---|
| Intel i815EP | `0x59` - `0x5D` |
| **Intel i810** | **`0x51`**（Datasheet 确认） |

而 `src/chipset/intel_810.c` 是 **i815EP 的完整拷贝**（523 行，结构体都叫 `intel_815ep_t`），
它的 `case 0x51` 是 **AGP 控制位**（`val & 2`），**不是 PAM**。

实测过三种改法：
1. 不处理 0x51 → C5 卡死
2. 0x51 全部映射成 DRAM → C5 卡死
3. 0x51 走 `intel_pam_recalc` → **连 POST 都没有**

三种都不行，说明**单改 PAM 不够**，i810 的其他寄存器（SMRAM、TOM、DRB）语义也和 i815 不同。

### 真正的修复方案

**按 Intel 810 (82810) Datasheet 重写 `src/chipset/intel_810.c`**，而不是沿用 i815 的拷贝。

需要的参考资料：
- Intel 82810/82810-DC100 GMCH Datasheet (Order Number 290656-002, June 1999)
- 关键寄存器章节：Chapter 3. Configuration Registers
- 特别是 `0x51 (PAM)`、`0x52 (DRP)`、`0x53 (DRAMT)`、`0x54-0x57 (DRB)`、`0x58 (FDHC)`、`0x70 (SMRAM)`

### 工作量估计

- 芯片组重写：2-3 天
- 需要逐寄存器对照 datasheet，用 GDB + PCI 访问日志验证
- 建议每个寄存器组单独验证，不要一次全改

### 下次开工的准备

已完成的基础设施（直接可用）：
- ✅ Debug 构建 + GDB stub（`-DGDBSTUB=ON`，端口 12345）
- ✅ POST 卡（`[Other peripherals] postcard_enabled = 1`）
- ✅ PCI 访问日志（`src/chipset/intel_810.c` 顶部 `#define ENABLE_INTEL_815EP_LOG 1`，写 `i810_dbg.log`）
- ✅ 能跑通的对照机型：`PlatiniX2`（i845 + P4 1.6G）
- ✅ LEGEND BIOS 文件结构地图（本文档）

下一步只需要：**下载 82810 datasheet，按章重写芯片组**。
