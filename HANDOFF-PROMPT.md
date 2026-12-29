# 给 GPT-6.3 Astra 的接手指令（可直接复制）

---

你在接手一个叫 **LegendBox** 的项目（86Box 的分叉，目标是跑联想 Legend 时代的老机器）。

**第一步**：读 `F:\Code\PCBox\HANDOFF.md`（一页纸接手书）。

**第二步**：

```bash
cd /f/Code/PCBox
git log --oneline -5
git status
tail -80 PROGRESS.md
```

**第三步**：先处理 `git status` 里的未提交改动（`HANDOFF.md` §6 有说明）。

**第四步**：问用户「继续修开天 2080，还是先修 3 个崩溃的 QDI 机型？」

---

### 关键约束

- 构建：`export PATH=/mingw64/bin:$PATH && ninja -C build-debug -j4`（MSYS2 mingw64，不是 UCRT64）
- 改 `machine.h` 要重编 350 个文件，8 分钟
- 别中途 Ctrl+C（会截断 exe）
- ROM 在 `F:\Code\PCBox\build\src\roms\machines\<机型>\`，不在 git 里
- 调试日志：`-L <文件>` 启动

### 当前进度

```
✅ 5 个机型完整可用（qdi_advance10b / qdi_brillianx3 / platinix2 / platinix2e / sx2ep）
⚠️ 4 个能启动未测试（qdi_ba1 / qdi_kd7 / qdi_winnex1 / qdi_p7b）
❌ 3 个崩溃（qdi_kudoz7 / qdi_legenxv / qdi_superb4v）
🔬 1 个研究中（开天 2080，卡在真 BIOS 早期，INT 06 死循环）
```
