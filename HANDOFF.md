# HANDOFF — 给 GPT-6.3 Astra 的项目接手书

> 写给下一个接手 LegendBox 的 AI。项目状态：**2026-12-29**，
> 活跃分支 `pcbox`，最新提交 `9433f1243`。
> 你读完这一页就能上手，**不要先读全部历史文档**（60KB 的 TASK 文件很吵）。

---

## 0. 一句话状态

**LegendBox = 86Box 的分叉**，目标是跑联想 Legend 时代的老机器。

| 项 | 状态 |
| --- | --- |
| 能完整启动的机型 | 5 个（见 §3）|
| 能启动但未充分测试 | 4 个 |
| 崩溃待修 | 3 个 |
| 研究中（开天 2080）| 1 个，**卡在真 BIOS 早期** |
| 待清的实验性改动 | 3 个文件有未提交改动（见 §6）|

---

## 1. 立刻要做的三件事

```bash
cd /f/Code/PCBox
git log --oneline -5        # 看最近提交
git status                   # 看有没有未提交的实验改动
tail -80 PROGRESS.md         # 看最后进度
```

**然后问用户：**「继续修开天 2080，还是先修那 3 个崩溃的 QDI 机型？」

---

## 2. 环境（写死的，别猜）

```
源码      F:\Code\PCBox            （git 仓库，分支 pcbox）
debug 构建 F:\Code\PCBox\build-debug\src\LegendBox.exe
虚拟机    F:\VM\Machines\LegendBox\<名字>\  （每个有 legendbox.cfg）
ROM       F:\Code\PCBox\build\src\roms\machines\<机型>\
原始 BIOS F:\BIOS\
打包成品  F:\Code\LegendBox-debug.zip（历史产物，可能过期）
```

**工具链**：MSYS2 `C:\msys64\mingw64\bin`（不是 UCRT64！）+ CMake + Ninja

```bash
export PATH=/mingw64/bin:$PATH
ninja -C build-debug -j4
```

**注意**：

- 改 `src/include/86box/machine.h` → **约 350 个文件重编，要 8 分钟**
- 中途 Ctrl+C 会把 `LegendBox.exe` 截断成半截（149 MB vs 正常 174 MB），下次启动闪退
- `F:\Code\PCBox\build-debug\src\roms` 是 **junction** → 指向 `build\src\roms`
- `build\` 被 .gitignore 忽略，**ROM 文件不在 git 里**

---

## 3. 机型现状

### ✅ 完整可用（能装系统）

```
qdi_advance10b   VIA Apollo Pro 133A   (Advance 10B/10E/10F)
qdi_brillianx3   Intel 440BX          (BrillianX III)
platinix2        Intel 845            (PlatiniX 2)
platinix2e       Intel 845E           (PlatiniX 2E)
sx2ep            Intel 815EP          (SX2EP)
```

### ⚠️ 能启动但没充分测试

```
qdi_ba1      Intel 430TX
qdi_kd7      VIA Apollo MVP3
qdi_winnex1  Intel 810
qdi_p7b      Intel 440BX
```

### ❌ 崩溃（优先修）

```
qdi_kudoz7    VIA Apollo MVP3  → 先试南桥 via_vt82c596b_device
qdi_legenxv   Intel 440LX      → 查 SIO 变体参数
qdi_superb4v  VIA Apollo VP3   → 查 VP3 + SIO 组合
```

### 🔬 研究中：开天 2080（`lenovo_kaitian_2080`）

**硬件规格（已查证官方）**：

```
Intel 82810E (810E) + Intel ICH2 (82801BA) + Winbond W83627HF + RTL8101L
真机 CPU：Celeron Tualatin（Socket 370）
```

**当前状态**：

```
POST 轨迹：C0 → C1 → C3 → C5 → 然后 INT 06 死循环
@ 0000:8000（在 FF 填充区上执行）
@ CR0 = 0x60000010（实模式，PE=0）
```

**已查明（文档 §6.10–6.34 有完整过程）**：

1. 主 BIOS 是 **LHA `-lh5-` 压缩包**，解出 128 KB 主 BIOS
2. BootBlock 的校验算法：`sum(image[0x20000:0x6FFFE]) == image[0x6FFFE]` → **通过**
3. 内存布局：`0x0000-0x7FFF` 几乎全零（IVT 没建），`0x8000-0xFFFF` 整片 FF
4. 机型标志 `MACHINE_PS2_NOISA` 会清掉 KBC 的 BAT 位 → 已改 `MACHINE_AT`
5. 影子拷贝例程（0x71090）从 **0x10000** 读源（那里是空的 → 拷进去全是 FF）

**卡点**：BootBlock 的影子拷贝读到空源 → `0xE0000` 是 FF → 跳进去执行 FF → 非法指令死循环。

---

## 4. 最容易踩的坑（血泪教训）

### 坑 1：漏配 Super I/O → 静默失败

Award BIOS 没有 SIO 就建不了中断控制器，**所有 INT 跳 0000:0000**，
表现为「黑屏 + 低内存乱跳」，**不报任何错**。

```c
device_add_params(&w83977_device, (void *)(W83977TF | W83977_AMI | W83977_NO_NVR));
```

### 坑 2：CPU 型号写错 → 静默换成 OverDrive

```
pentium_mmx  ✗ 不存在（正确：pentium_p55c）
pentium2     ✗ 不存在（正确：pentium2_deschutes / klamath）
CPU_PKG_SOCKET7 / SUPER_SOCKET7  ✗ 不存在（正确：CPU_PKG_SOCKET5_7）
```

写错不报错，程序会悄悄换成 OD 版。对比运行后 `legendbox.cfg` 里的 `cpu_family` 就能发现。

### 坑 3：倍频写 MACHINE_MULTIPLIER_FIXED → CPU 被替换

```c
.min_multi = MACHINE_MULTIPLIER_FIXED,   /* ✗ 程序没法挑 CPU */
```

改成实际范围（如 1.5–5.5）才行。

### 坑 4：bus_flags 选错 → KBC 状态位被清

```c
dev->p2 = 0xcd;                          /* bit2 = BAT 完成 */
if (machine_has_flags_ex(MACHINE_PS2_KBC))
    write_p2(dev, 0x4b);                 /* **bit2 被清掉** */
else
    write_p2(dev, 0x8f);                 /* bit2 保留 */
```

**带 ISA 槽的板子用 `MACHINE_AT`**，不要用 `MACHINE_PS2_NOISA`（它包含 `MACHINE_PS2_KBC`）。

### 坑 5：改 ROM 做实验要删 NVR 镜像

```powershell
Remove-Item 'F:\VM\Machines\LegendBox\<VM>\nvr\<machine>.bin' -Force
```

不删的话旧的 flash 镜像会盖住你的补丁。

---

## 5. 调试手段速查

### “黑屏”先做三件事

```
1. 量 CPU 时间 → 满载说明在跑，不是卡死
2. 读 CR0 → bit0=PE，判断实模式/保护模式
3. 看 [INT] 日志 → 有 INT 06 说明非法指令 + IVT 没建
```

### 抓 POST 码

```c
/* src/device/postcard.c 顶部 */
#define ENABLE_POSTCARD_LOG 1
```

启动时加 `-L <日志文件>`，日志里会出现 `[CS:IP] POST: xx` 行。

### 抓中断号

`src/cpu/386_common.c` 的 `x86_int()` 里已有一条 `pclog`：

```c
pclog("[INT] %02X at %04X:%04X -> %04X:%04X\n", num, CS, cpu_state.oldpc, cs, cpu_state.pc);
```

### GDB 连接

```
target remote 127.0.0.1:12345
info registers eip cs cr0
x/16xb 0x80000
```

**注意**：

- 先启动模拟器，等 3~5 秒再连
- 同步执行 gdb 会卡住 → **后台进程 + 重定向到文件**
- 断点不一定生效（这个 stub 的断点支持有问题）
- **EIP 不一定是线性地址**：先读 CR0 的 PE 位

---

## 6. 未提交的改动（接手后先处理）

```
src/device/postcard.c        +1   #define ENABLE_POSTCARD_LOG 1
src/machine/m_at_socket370.c +16  开天 2080 的 RAM preload 实验
src/mem/mem.c                +1   mem_zero 日志
```

这三个是上一位调试时留下的实验性改动。**RMS preload 已被证明无效**
（写进 RAM 后 BIOS 又覆盖了）。建议：

1. 先 `git stash` 或 `git checkout -- <file>` 回退
2. 再按 §7 的方向重新开始

---

## 7. 下一步建议（按优先级）

### A. 开天 2080（研究中）

卡在：影子拷贝从 0x10000 读源，但那里是空的（FF）。

方向：

1. **让 0x10000 真的有解压产物** —— 而不是被 BIOS 后来覆盖掉
2. 查 BIOS 为什么把 0x10000 覆盖了（谁写的 0xFF）
3. 检查 i810 的 SMRAM / TSEG / DRB 配置

### B. 三个崩溃的 QDI 机型

优先试南桥变体（`via_vt82c596b_device` 等）和 SIO 参数（`W83977EF/F/TF`）。

### C. 完善文档

`PROGRESS.md`、`QUICKSTART.md`、`TASK-add-machines.md` 是长期资产，改完记得更新。

---

## 8. 工作习惯（前任总结）

1. **改完就提交**，提交信息写「为什么」而不只是「改了什么」
2. **实验结果要记录**，尤其是**无效**的尝试 —— 下一个 AI 不该重复踩坑
3. **不要连续试同一个思路**，一个方向试两三次没进展就换
4. 用户说「不要死磕」时，是真的让你换方向
5. 编译前先 `git status` 确认没有半截的改动

---

## 9. 文档地图（按需查）

| 文件 | 内容 |
| --- | --- |
| **本文件** | 接手必读，一页纸 |
| `CHEATSHEET.md` | 一页纸速查（更短）|
| `QUICKSTART.md` | 上手指南（编译、坑、加机型流程）|
| `PROGRESS.md` | 时间线进度（最新在最下面）|
| `TASK-add-machines.md` | 技术细节汇编（60KB，**开天 2080 在第 6 章**）|

---

## 10. 一句提醒

**先读 `git log --oneline -5` 和 `PROGRESS.md` 的末尾**，
再决定干什么。别从头读 60KB 的 TASK 文件。
