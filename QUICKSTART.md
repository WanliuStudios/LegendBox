# QUICKSTART — 给接手这个项目的 AI

> 最后更新：2026-12-12
> 如果你是一个刚被唤醒、要接着干活的 AI，**先读完这一页**，再去翻别的文档。

---

## 一、这是什么

**LegendBox** —— 从 [86Box](https://github.com/86Box/86Box) 分叉出来的 PC 模拟器。

- 目标：跑 **联想 Legend 时代**的老机器（Legend 是 Lenovo 之前的品牌名）
- 语言：C / C++，构建用 **CMake + Ninja + MSYS2 mingw64**
- 授权：**GPL v2**（继承自 86Box）

开发机：`i3-6100U / 8GB / 256GB SSD + 500GB HDD`，**内存紧张，别开太多并行编译**。

---

## 二、五分钟上手

### 编译

```bash
# 用 MSYS2 MinGW64 环境（不是 UCRT64）
export PATH=/mingw64/bin:$PATH
cmake -G Ninja -B build-debug -DCMAKE_BUILD_TYPE=Debug -DGDBSTUB=ON
ninja -C build-debug -j4
```

**注意**：

- 改 `src/include/86box/machine.h` 会触发 **约 350 个文件重编**，要 **8 分钟**左右
- 只改 `machine_table.c` 或某个机器的 `.c`，通常 1~2 分钟
- **别中途 Ctrl+C**：会把 `LegendBox.exe` 截断成半截文件，下次启动直接闪退
  （症状：exe 从 174 MB 缩到 149 MB，报 `The system cannot execute the specified program`）
  修复：删掉 exe 重新 `ninja`

### 跑起来

```bash
./build-debug/src/LegendBox.exe -P F:/VM/Machines/LegendBox/<虚拟机名>
```

**GDBSTUB 说明**：

- 带 `-DGDBSTUB=ON` 编译出的版本会**先暂停等调试器**
- 我们已经改过 `src/gdbstub.c`，现在**默认直接运行**
- 需要调试时连 `127.0.0.1:12345`

---

## 三、必须知道的四个坑

### 坑 1：`build/src/roms` 和 `build-debug/src/roms` 是同一个目录

`build-debug/src/roms` 是个 **junction**，指向 `build/src/roms`。
所以改 ROM 文件只需要改 `build/src/roms/` 那一份。

### 坑 2：Flash 器件会接管 BIOS 读取

挂了 `sst_flash_*_device` 之后：

- `sst_init()` 会 `mem_mapping_disable(&bios_high_mapping)`
- **我们从 86Box 上游改成了只关高地址映射**，低地址 `0x80000-0xDFFFF` 保留
- 如果发现 `0x80000` 读到全 `0`，说明普通 ROM 映射被关了

### 坑 3：GDB stub 的 `EIP` 不一定是线性地址

**这是最容易浪费时间的地方。**

```
CR0 = 0x10    → PE=0，实模式，CS 是段值，线性地址 = CS*16 + EIP
CR0 = 0x11    → PE=1，保护模式，CS 是选择子，必须查 GDT 才知道基址
```

**判断方法**：先读 `CR0`，看 bit0（PE）。

### 坑 4：给机型配硬件时，漏了 Super I/O 会静默失败

Award BIOS **没有 SIO 就建不了中断控制器**，所有 `INT` 全跳 `0000:0000`，
表现为「黑屏 + 在低内存乱跳」，**不会报任何错**。

正确的写法参考 @@src/machine/m_at_slot1.c@@：

```c
device_add_params(&w83977_device, (void *)(W83977TF | W83977_AMI | W83977_NO_NVR));
```

---

## 四、加一台新机器要动哪几个文件

以 `qdi_p7b` 为例：

| 步骤 | 文件 | 干什么 |
| --- | --- | --- |
| 1 | `build/src/roms/machines/qdi_p7b/` | 放 BIOS 文件 |
| 2 | `src/machine/m_at_*.c` | 写 `machine_at_qdi_p7b_init()` |
| 3 | `src/include/86box/machine.h` | 加 `extern int machine_at_qdi_p7b_init(const machine_t *);` |
| 4 | `src/machine/machine_table.c` | 加表项 |

### 表项的关键字段

```c
.internal_name     = "qdi_p7b",
.chipset           = MACHINE_CHIPSET_INTEL_440BX,   /* 芯片组 */
.init              = machine_at_qdi_p7b_init,
.cpu               = {
    .package     = CPU_PKG_SLOT1,     /* CPU 封装 */
    .min_bus     = 66666667,          /* 最小总线频率 */
    .max_bus     = 333333333,         /* 最大总线频率 */
    .min_voltage = 1300,
    .max_voltage = 3500,
    .min_multi   = 2.0,               /* **不要写 MACHINE_MULTIPLIER_FIXED** */
    .max_multi   = 5.0,
},
.bus_flags = MACHINE_AT,              /* 详见坑 5 */
```

### 坑 5：`bus_flags` 选错会导致 KBC 状态位被清

```c
dev->p2 = 0xcd;                          /* bit2 = BAT 完成 */
if (machine_has_flags_ex(MACHINE_PS2_KBC))
    write_p2(dev, 0x4b);                 /* **bit2 被清掉** */
else
    write_p2(dev, 0x8f);                 /* bit2 保留 */
```

**带 ISA 槽的板子应该用 `MACHINE_AT`**（或 `MACHINE_PS2_A97`），
**不要用 `MACHINE_PS2_NOISA`** —— 它包含 `MACHINE_PS2_KBC`。

### 两个必须查准的名字

**1. CPU 封装**（在 `src/include/86box/cpu.h` 附近）：

```
CPU_PKG_SOCKET5_7    ← Socket 5/7 通用（**没有 SOCKET7 / SUPER_SOCKET7**）
CPU_PKG_SLOT1
CPU_PKG_SOCKET370
CPU_PKG_SOCKET478
```

**2. CPU 型号 internal_name**（在 `src/cpu/cpu_table.c`，共 124 个）：

```
pentium_p54c          ← 普通 Pentium（**无 MMX**）
pentium_p55c          ← **Pentium MMX**（没有 pentium_mmx 这个名字）
pentium2_deschutes
pentium2_klamath
k6_2 / k6_3
celeron_mendocino / celeron_coppermine / celeron_tualatin
```

**名字写错不会报错**，程序会静默换成 OverDrive 版本（`pentium2_od` 之类）。
判断方法：对比你写的和运行后 `legendbox.cfg` 里的 `cpu_family`。

---

## 五、当前机器状态

### 完整可用（能装系统）

| 机型 | 芯片组 |
| --- | --- |
| `qdi_advance10b` | VIA Apollo Pro 133A |
| `qdi_brillianx3` | Intel 440BX |
| `platinix2` | Intel 845 |
| `platinix2e` | Intel 845E |
| `sx2ep` | Intel 815EP |

### 能启动，未充分测试

```
qdi_ba1       Intel 430TX
qdi_kd7       VIA Apollo MVP3
qdi_winnex1   Intel 810
qdi_p7b       Intel 440BX
```

### 崩溃（待修）

| 机型 | 可能原因 |
| --- | --- |
| `qdi_kudoz7` | 南桥可能是 `via_vt82c596b` 而非 `586b` |
| `qdi_legenxv` | SIO 变体参数 |
| `qdi_superb4v` | VP3 + SIO 组合 |

### 研究中（开天 2080）

**详见 `TASK-add-machines.md` 第 6 章。** 简要：

- 主板：联想开天 2080 / 技嘉 GA-6IWMI（OEM）
- 真机规格：**82810E + ICH2 + Winbond W83627HF**（已查证）
- BIOS 是 **LHA `-lh5-` 压缩包**，已解出 128KB 主 BIOS
- 当前卡在：真 BIOS 早期跳进 `0x8000-0xFFFF`（全 `FF`）触发非法指令死循环

---

## 六、调试手段速查

### 抓 POST 码

`src/device/postcard.c` 顶部取消注释：

```c
#define ENABLE_POSTCARD_LOG 1
```

然后用 `-L <日志文件>` 启动。

### 抓中断号

`src/cpu/386_common.c` 的 `x86_int()` 里已有一条 `pclog`：

```c
pclog("[INT] %02X at %04X:%04X -> %04X:%04X\n", num, CS, cpu_state.oldpc, cs, cpu_state.pc);
```

**如果你的机器出现「黑屏 + 不停跑」，先看这个日志。**

### 抓端口访问

```c
static uint8_t my_read(uint16_t port, void *priv) { pclog("IN  %03X\n", port); return 0xFF; }
static void    my_write(uint16_t port, uint8_t v, void *priv) { pclog("OUT %03X=%02X\n", port, v); }
io_sethandler(0x0295, 2, my_read, NULL, NULL, my_write, NULL, NULL, NULL);
```

### 读内存（GDB）

```bash
gdb -batch -x cmds.txt
```

```
set pagination off
set confirm off
target remote 127.0.0.1:12345
x/16xb 0x80000
dump binary memory C:/tmp/mem.bin 0x0 0x10000
info registers eip cs cr0
quit
```

**注意**：

- 先启动模拟器，**等 3~5 秒**再连
- 同步执行 gdb 会卡住，**用后台进程 + 重定向到文件**
- 断点不一定生效（这个 stub 的断点支持有问题）

### 改 ROM 做实验

改完记得：

```powershell
# **必须删掉这个文件**，否则旧镜像会盖住你的补丁
Remove-Item 'F:\VM\Machines\LegendBox\<VM>\nvr\lenovo_kaitian_2080.bin'
```

---

## 七、文档地图

| 文件 | 内容 |
| --- | --- |
| **QUICKSTART.md**（本文件）| 上手必读 |
| `PROGRESS.md` | 按时间线的开发进度，**最新在最下面** |
| `TASK-add-machines.md` | 加机型的技术细节，**开天 2080 的完整调查在第 6 章** |
| `README.md` | 项目介绍 |
| `doc/legend-bios-imd-format.md` | Legend BIOS 的 IMD 格式说明 |
| `doc/icon-redesign-and-blog.md` | 图标重设计 + 博客搭建记录 |

---

## 八、工作习惯约定

1. **改完就提交**，提交信息写清楚「为什么」而不只是「改了什么」
2. **实验结果要记录**，尤其是**无效**的尝试 —— 下一个 AI 不该重复踩坑
3. **不要连续试同一个思路**，一个方向试两三次没进展就换
4. 用户说「不要死磕」的时候，真的是让你换方向
5. 编译前先 `git status` 确认没有半截的改动

---

## 九、常用路径

```
源码        F:\Code\PCBox
debug 构建  F:\Code\PCBox\build-debug
虚拟机      F:\VM\Machines\LegendBox\<名字>\
ROM         F:\Code\PCBox\build\src\roms\machines\<机型>\
原始 BIOS   F:\BIOS\
解压的镜像  F:\VM\Images\
博客源码    F:\Code\WanliuStudios-blog
打包成品    F:\Code\LegendBox-debug.zip
```

---

## 十、接手第一件事

```bash
cd /f/Code/PCBox
git log --oneline -15        # 看最近做了什么
tail -100 PROGRESS.md        # 看当前进度
git status                   # 确认工作区干净
```

然后问用户：**「接着修开天 2080，还是继续加机型？」**
