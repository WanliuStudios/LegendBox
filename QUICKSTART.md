# QUICKSTART —— 给接手的 AI 助手

> 你是来接替一个正在进行中的项目。读完这份就能开工，**不要先读其他文档**。
> 需要深入时再看文末的索引。

---

## 0. 三十秒理解项目

**LegendBox** —— 模拟 LEGEND 品牌电脑（联想 2003 年改名 Lenovo 之前的品牌）的低层模拟器。
基于 86Box，GPLv2+。相对上游的增量：**Pentium III** 和 **Socket 423/478 的 Pentium 4**。

仓库 `F:\Code\PCBox`，分支 `pcbox`。

---

## 1. 环境（照抄即可）

```powershell
# 每个 PowerShell 会话先执行这一行
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM='MINGW64'; $env:MSYSTEM_PREFIX='C:/msys64/mingw64'
```

| 项 | 路径 |
| --- | --- |
| 主仓库 | `F:\Code\PCBox` |
| ROM | `F:\Code\PCBox\build\src\roms\` |
| BIOS 原始素材 | `F:\BIOS\` |
| VM 配置 | `F:\VM\Machines\LegendBox\` |
| Release 产物 | `build\src\LegendBox.exe` |
| Debug 产物 | `build-debug\src\LegendBox.exe`（含 GDB stub）|

---

## 2. 编译

```powershell
# Release（约 25 分钟，i3-6100U 四线程）
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
      -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe ^
      -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe
ninja -C build -j4

# Debug（带 GDB stub）
cmake -S . -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGDBSTUB=ON ^
      -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe ^
      -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe
ninja -C build-debug -j4
```

**增量编译**：改一个 `.c` 约 1 分钟；改 `machine.h` 会触发 350 个文件重编，约 8 分钟。

---

## 3. 运行与调试

```powershell
# 启动（-P 指定 VM 目录）
LegendBox.exe -P "F:\VM\Machines\LegendBox\LI845Q"
```

**⚠️ Debug 版会暂停 CPU 等 GDB 连接**，不连的话 POST 卡只显示 `---`：

```bash
gdb -batch -ex "set pagination off" -ex "target remote 127.0.0.1:12345" -ex "continue"
```

**POST 卡**：配置写在 `[Other peripherals]` 段（写 `[General]` 无效）：
```ini
[Other peripherals]
postcard_enabled = 1
```

**PCI 访问日志**：`src/chipset/intel_810.c` 顶部取消注释：
```c
/* #define ENABLE_INTEL_815EP_LOG 1 */
```
然后启动加 `-L 日志文件`。

---

## 4. 当前状态

### ✅ 能跑

| 机型 | 内部名 | 芯片组 | BIOS |
| --- | --- | --- | --- |
| `[Intel i845] Legend QDI L-I845Q (PLATINIX-8)` | `li845q` | i845 | `roms/machines/li845q/L-I845Q.BIN`（512 KB）|
| `[Intel i845] QDI PlatiniX 2` | `platinix2` | i845 | `roms/machines/platinix2/P2_V23.BIN`（256 KB）|

两台都能完整 POST，P4 1.6 GHz / 256 MB。

### ❌ 卡住

| 机型 | 内部名 | 问题 |
| --- | --- | --- |
| `[i810T] Lenovo Kaitian 2080 (Gigabyte GA-6IWMI)` | `lenovo_kaitian_2080` | **POST 卡在 C5** |

---

## 5. C5 卡死的原因（已诊断，未修复）

`src/chipset/intel_810.c` 是从 **i815EP 完整移植**的（结构体还叫 `intel_815ep_t`），
寄存器语义全是 i815 的。

| 芯片组 | PAM 寄存器位置 |
| --- | --- |
| i815EP | `0x59` - `0x5D` |
| **i810 (82810)** | **`0x51`** |

BIOS 往 `0x51` 写 PAM 时，代码当成了 AGP 控制位。

**试过三种改法，全失败**：不处理 / 全映射 DRAM / 走 `intel_pam_recalc`。

**结论**：单改 PAM 不够，SMRAM/TOM/DRB 语义也不同。

### 修复方案

**按 Intel 82810 GMCH Datasheet（Order 290656-002, June 1999）重写
`src/chipset/intel_810.c`**，重点 Chapter 3。工作量 2-3 天。

---

## 6. 加新机型（最常见任务）

三步，以加一个 i845 板子为例：

### ① 放 BIOS

```
roms/machines/<机型名>/<BIOS文件名>
```

### ② 写 init 函数

在 `src/machine/m_at_socket478.c`（或 `m_at_socket370.c`）末尾加：

```c
int
machine_at_<机型名>_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/<机型名>/<BIOS文件>",
                           0x00100000 - 512 * 1024, 512 * 1024, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_bus_slot(0, 0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_bus_slot(0, 0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_bus_slot(0, 0x1e, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_bus_slot(0, 0x1f, PCI_CARD_SOUTHBRIDGE, 1, 2, 8, 4);
    pci_register_bus_slot(2, 0x02, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x03, PCI_CARD_NORMAL,      5, 6, 7, 8);

    device_add(&intel_845_device);
    device_add(&intel_ich2_device);
    device_add(&w83627hf_no_port_92_device);
    device_add(&sst_flash_49lf004_device);   /* 4 Mbit = 512 KB */
    intel_845_spd_init();

    return ret;
}
```

### ③ 注册

1. `src/include/86box/machine.h` 加声明：
   ```c
   extern int machine_at_<机型名>_init(const machine_t *);
   ```

2. `src/machine/machine_table.c` 加条目（照抄 `li845q` 那条改名字和 init）

---

## 7. 踩坑清单（会浪费你时间的）

| # | 坑 | 正确做法 |
| --- | --- | --- |
| 1 | GDB stub 启动后 CPU 暂停 | 先连 GDB 再 `continue` |
| 2 | `postcard_enabled` 写错段 | 必须放 `[Other peripherals]` |
| 3 | 改 `machine.h` 触发全量重编 | 尽量别动，或一次改完 |
| 4 | BIOS 加载地址写死 | 用 `0x00100000 - size`，别硬编码 |
| 5 | LEGEND BIOS 截断加载 | **必须完整 512 KB**，截断会 checksum 错 |
| 6 | 22 端口被封 | SSH 走 443（`~/.ssh/config` 已配好）|
| 7 | GitHub 设置页弹窗点崩 | `Change visibility` 手动点 |

---

## 8. 需要深入时读这些

| 文档 | 什么时候读 |
| --- | --- |
| `PROGRESS.md` | 想看完整项目背景、历史提交、用量记录 |
| `doc/legend-bios-imd-format.md` | 要处理 LEGEND BIOS 的 `IMD$` 封装 |
| `doc/icon-redesign-and-blog.md` | 要改图标或博客 |
| `doc/fast_dynarec.md` | 要动动态重编译 |

---

## 9. 相关仓库

| 仓库 | 用途 |
| --- | --- |
| `WanliuStudios/LegendBox` | 本仓库 |
| `WanliuStudios/LegendBox-roms` | ROM 集合（public）|
| `WanliuStudios/.github` | 组织主页 |
| `WanliuStudios/wanliustudios.github.io` | 博客 |

---

## 10. 提交规范

```bash
# 不要提交这些
build/ build-debug/ *.bak *.log

# 提交信息用英文，说明做了什么和为什么
git add <具体文件>          # 别用 git add -A
git commit -F 消息文件       # 多行提交信息
git push origin pcbox
```

**当前工作区应该是干净的。** 如果不是，先 `git status` 看清楚再动。
