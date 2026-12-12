# CHEATSHEET — 一页纸速查

> 赶时间就看这个。详细内容在 `QUICKSTART.md`。

---

## 项目

```
LegendBox = 86Box 的分叉，跑联想 Legend 时代老机器
C/C++ + CMake + Ninja + MSYS2 mingw64 (不是 UCRT64)
GPL v2
```

## 编译

```bash
export PATH=/mingw64/bin:$PATH
ninja -C build-debug -j4
```

⚠️ 改 `machine.h` = 重编 350 文件 = 8 分钟。**别中途 Ctrl+C**（会把 exe 截断）。

## 运行

```bash
./build-debug/src/LegendBox.exe -P F:/VM/Machines/LegendBox/<名字>
```

---

## 五个坑（按踩坑频率排序）

| # | 坑 | 症状 | 解法 |
| --- | --- | --- | --- |
| 1 | `TASK-add-machines.md` 找不到线索 | 反复试同一个思路 | 翻第 6.20–6.34 节，已经试过很多 |
| 2 | 漏配 Super I/O | 黑屏 + 低内存乱跳，**不报错** | 加 `w83977_device` |
| 3 | CPU 型号写错 | **不报错**，静默换成 OverDrive | 对比运行后 cfg 里的 `cpu_family` |
| 4 | `bus_flags` 用了 `MACHINE_PS2_NOISA` | KBC 状态位被清 | 带 ISA 槽用 `MACHINE_AT` |
| 5 | ROM 补丁不生效 | 改了没反应 | **删掉 `nvr\<machine>.bin`** |

---

## 名字对照（最容易写错）

```
CPU_PKG_SOCKET7        ✗ 不存在
CPU_PKG_SOCKET5_7      ✓ Socket 5/7 通用
CPU_PKG_SUPER_SOCKET7  ✗ 不存在

pentium_mmx            ✗ 不存在
pentium_p55c           ✓ Pentium MMX
pentium_p54c           ✓ 普通 Pentium（无 MMX）

pentium2               ✗ 不存在
pentium2_deschutes     ✓
```

---

## 调试速查

### “黑屏”先做三件事

```
1. 量 CPU 时间 → 满载说明在跑，不是卡死
2. 读 CR0 → bit0=PE，判断实模式/保护模式
3. 看 [INT] 日志 → 有 INT 06 说明非法指令 + IVT 没建
```

### GDB 连接

```
target remote 127.0.0.1:12345
info registers eip cs cr0
x/16xb 0x80000
```

⚠️ 必须先启动模拟器等 3~5 秒；用后台进程别用同步执行。

### 打开日志开关

```c
/* src/device/postcard.c */
#define ENABLE_POSTCARD_LOG 1
```

启动时加 `-L <日志路径>`。

---

## 加机型（4 步）

```
1. build/src/roms/machines/<机型>/   ← 放 BIOS
2. src/machine/m_at_*.c              ← 写 machine_at_xxx_init()
3. src/include/86box/machine.h       ← extern 声明
4. src/machine/machine_table.c       ← 加表项
```

---

## 当前状态

```
✅ 完整可用  advance10b / brillianx3 / platinix2 / platinix2e / sx2ep
✅ 能启动    qdi_ba1 / qdi_kd7 / qdi_winnex1 / qdi_p7b
❌ 崩溃      qdi_kudoz7 / qdi_legenxv / qdi_superb4v
🔬 研究中    开天 2080（卡在真 BIOS 早期初始化）
```

---

## 接手第一句

```bash
git log --oneline -10 && tail -80 PROGRESS.md
```

然后问：**接着修开天 2080，还是继续加机型？**
