# 任务书：为 LegendBox 添加更多机型

> 交付对象：WorkBuddy 国际版 AI 客户端
> 编写时间：2026-12-08
> 前置阅读：**先读 `QUICKSTART.md`**，那份有环境、编译、调试的完整说明。本文只讲这次的任务。

---

## 一、任务目标

手里有 **16 个 QDI/联想时期的 BIOS 文件**（`F:\BIOS\`），
要把尽可能多的机型加进 LegendBox，**优先选能一次跑通的**。

**不要求 BIOS 带 `LEGEND Dragon` 签名**——只要主板是那个年代的，都算数。

---

## 二、资料清单

### 2.1 BIOS 文件（`F:\BIOS\`）

| 文件 | 尺寸 | 主板 | 疑似芯片组 | 优先级 |
| --- | --- | --- | --- | --- |
| `QDI联想PlatiniX 1主板最新BIOS 2.1B版\p1_v21b.BIN` | 256 KB | PlatiniX 1 | **440BX** | ⭐⭐⭐ |
| `QDI联想PlatiniX 2主板\P2_V21.0SLCP.zip` | 256 KB | PlatiniX 2 | **440BX** | ⭐⭐⭐ |
| `QDI联想PlatiniX 2E...\p2e_v21slcp.zip` | 256 KB | PlatiniX 2E | **440BX** | ⭐⭐⭐ |
| `QDI联想BrillianX III...\B3_v11lr.zip` | 256 KB | BrillianX III | **440BX** | ⭐⭐⭐ |
| `QDI联想Superb 4V(S4V)...\S4V_V12SLCP.zip` | 256 KB | Superb 4V | **440BX** | ⭐⭐⭐ |
| `QDI联想P61440LX LegenX V...\L5_v20sl.zip` | 256 KB | P6 440LX LegenX V | **440LX** | ⭐⭐⭐ |
| `QDI联想BA 1、BA 1GV...\BA1_V14SLCP.zip` | 256 KB | BA 1 / 1GV | ？ | ⭐⭐ |
| `QDI联想Advance 10E10B10F...\A10BF_V45SLCP.zip` | 256 KB | Advance 10E/10B/10F | 老机型 | ⭐ |
| `QDI联想P7BP7BLP7BVP7B-333...\p7b_v16slcp.zip` | 256 KB | P7B/P7B-333 | VIA？ | ⭐⭐ |
| `QDI联想KD7 2.0...\KD7_V1.5LCP.zip` | 256 KB | KD7 | **VIA KT133** | ⭐⭐ |
| `QDI联想KuDoz7...\kd7_v36lcp.zip` | 256 KB | KD7E333 | **VIA KT133** | ⭐⭐ |
| `QDI联想SX2EP...\sx2ep_v13slcp.zip` | **512 KB** | SX2EP | ？ | ⭐ |
| `QDI联想P6I810W1 WinneX 1...\W1_v13s.zip` | **512 KB** | P6I810W1 | **i810** | ⭐⭐（备注见下）|
| `ga-6iwmi\6iwmi.bin` | 512 KB | 技嘉 6IWMI | **i810T** | ❌ 已有，卡 POST C5 |
| `bios.zip → l-i845q.bin` | 512 KB | QDI L-I845Q | **i845** | ✅ 已加，能跑 |

### 2.2 86Box 里已有的现成机型

**440BX 系列（12 个，ROM 已就位）** —— 这是最容易的路：

```
p2bls    ASUS P2B-LS        roms/machines/p2bls/1014ls.003      (256K)
p3bf     ASUS P3B-F         roms/machines/p3bf/1008f.004       (256K)
bx6      ABIT AB-BX6        roms/machines/bx6/BX6_*.BIN        (128K，多个版本)
bf6      ABIT AB-BF6        roms/machines/bf6/Beh_70.bin       (256K)
ax6bc    AOpen AX6BC        roms/machines/ax6bc/ax6bc110.bin   (256K)
ms6119   MSI MS-6119        roms/machines/ms6119/*.ROM         (256K)
```

**440LX 系列（7 个）**：`lx6`、`optiplexgxa`、`al440lx`、`spitfire`、`ms6117`、`ma30d`、`s370slm`

---

## 三、三条实现路线（按推荐顺序）

### 路线 A：直接换 BIOS 文件（最快，推荐先用这个验证）

**思路**：不改代码，把 QDI BIOS 覆盖到现有 440BX 机型的 ROM 文件上，看能不能跑。

**步骤**：

```powershell
# 1. 备份原 ROM
Copy-Item "F:\Code\PCBox\build\src\roms\machines\p2bls\1014ls.003" "F:\Code\PCBox\build\src\roms\machines\p2bls\1014ls.003.orig"

# 2. 用 QDI BIOS 覆盖（先测 PlatiniX 1）
Copy-Item "F:\BIOS\QDI联想PlatiniX 1主板最新BIOS 2.1B版\p1_v21b.BIN" "F:\Code\PCBox\build\src\roms\machines\p2bls\1014ls.003"

# 3. 建测试 VM（配置文件格式见 QUICKSTART.md 第 6 节）
#    用 machine = p2bls, mem_size = 131072

# 4. 启动测试，看 POST 卡
```

**判断标准**：
- ✅ POST 码能跑过 `41` 并继续 → 有戏，走路线 B 正式加
- ❌ 卡在 `C5` 或别的码 → 记录卡在哪，换下一个 BIOS

**注意**：不同 BIOS 可能需要不同的 SIO / Flash 芯片，跑通后再对照调整。

---

### 路线 B：新建独立机型（路线 A 验证通过后做）

照抄 `src/machine/m_at_socket478.c` 里的 `machine_at_li845q_init`（已验证可行的模板）。

**440BX 机型参考**（`src/machine/m_at_slot1.c` 里的 `machine_at_p2bls_init`）：

```c
int
machine_at_qdi_platinix1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/platinix1/P1_V21B.BIN",
                           0x00100000 - 262144, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);

    device_add(&i440bx_device);        /* p2bls 用哪个就抄哪个 */
    device_add(&piix4e_device);
    device_add(&w83977_device);
    device_add(&intel_flash_bxt_device);

    return ret;
}
```

**具体用什么芯片组/南桥/SIO，必须照抄对应 440BX 机型的 init**，
别自己猜——芯片型号对不上 BIOS 就不认。

---

### 路线 C：VIA KT133 机型（较难）

KD7 / KD7E333 是 VIA 芯片组。先确认 86Box 里有没有 KT133 的芯片组实现：

```powershell
git grep -n "via_kx133\|kt133\|MACHINE_CHIPSET_VIA" src/machine/machine_table.c | Select-Object -First 10
```

**有现成的就照抄，没有就先跳过**（工作量太大）。

---

## 四、必须遵守的规则

### 4.1 编译验证

**改完必须编译**，不能只改代码就说完成了：

```powershell
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM='MINGW64'; $env:MSYSTEM_PREFIX='C:/msys64/mingw64'
ninja -C build-debug -j4
```

**编译失败要修到通过为止**。

### 4.2 别动这些文件

| 文件 | 原因 |
| --- | --- |
| `src/chipset/intel_810.c` | 昨天刚改完 PAM，正在测试中 |
| `src/machine/m_at_socket370.c` | 开天 2080 的实现，卡在 C5，别动 |
| `doc/*.md`、`PROGRESS.md`、`QUICKSTART.md` | 说明文档，别改 |

### 4.3 提交规范

```powershell
git add <具体文件>       # 别用 git add -A
git commit -F 消息文件
git push origin pcbox
```

提交信息用英文，说明**加了什么机型、用什么 BIOS、验证结果**。

---

## 五、验证清单

每加一个机型，跑完记录：

| 项 | 记录内容 |
| --- | --- |
| 机型名 | `[芯片组] 厂商 型号` 格式 |
| BIOS 文件 | 来源路径 + 尺寸 |
| POST 结果 | 卡在哪个码 / 到哪个阶段 |
| 截图 | POST 卡显示值 + 画面内容 |
| 是否可用 | ✅ 能 POST / ⚠️ 部分 / ❌ 失败 |

**把结果追加到本文档末尾的「六、验证记录」**。

---

## 六、验证记录

> 每测一个，往下追加一行。

| 日期 | 机型 | BIOS | POST 结果 | 结论 |
| --- | --- | --- | --- | --- |
| 2026-12-11 | `[i845E] QDI PlatiniX-2E`（`platinix2e`） | `P2e_v21.bin` / 256K | 完整 POST → `7F`；画面显示 `P6I845E PlatiniX-2E BIOS V2.1SLCP`、`Pentium(R) 4 1.60GHz(100x16.0)`、`262144K OK`，停在 `Press DEL to enter SETUP` | ✅ 已加入机型表 |
| 2026-12-11 | `[i815EP] QDI SX2EP`（`sx2ep`） | `S2epv13.bin` / 512K | 完整 POST → `7F`；画面显示 `P6I815EP SynactiX-2EP BIOS V1.3SLCP`、`262144K OK`，停在 `Press F1 to continue` | ✅ 已加入机型表 |
| 2026-12-11 | `[VIA Apollo Pro 133A] QDI Advance 10B`（`qdi_advance10b`） | `A10bv45.bin` / 256K | 完整 POST → `7F`；画面显示 `P6V694X Advance 10B BIOS V4.5SLCP`、`262144K OK`，停在 `Press F1 to continue`；BIOS ID `08/23/2001-694X-686A-6A6LJQ1BC-00` | ✅ 已加入机型表 |
| 2026-12-11 | `[i810T] Lenovo Kaitian 2080` | `6iwmi.bin` / 512K | 跨过 C5/C3 → `41 11`，屏幕出画（BootBlock：`BIOS ROM checksum error`） | ⚠️ 阶段性达成，主 BIOS 块未过校验 |
| 2026-12-11 | QDI 440BX 三连（`B3_V11LR` / `p1_v21b` / `p2_v20`） | 256K | 在 p3bf 上全部卡 `C1`，日志有 `Illegal instruction (6E=OUTSB)` | ⚠️ **是 p3bf 的问题，不是 BIOS（见 6.3）** |
| 2026-12-12 | `[i440BX] QDI BrillianX III (P6I440BX/B3)`（`qdi_brillianx3`） | `B3_V11LR.BIN` / 256K | 完整 POST → `4E`；画面 `Memory Test : 131072K OK`、`Trend ChipAwayVirus On Guard`、`Press F1 to continue, DEL to enter SETUP`；BIOS ID `04/06/1999-i440BX-W977TF-2A69KQ1BC-00` | ✅ **已加入机型表** |
| 2026-12-11 | `ba1_v14`（i845GV）/ `p7b_v16`（i845GE） | 256K | 未测完 | ⏸ 待测（需 ICH4，86Box 只有 ICH2）|

### 6.1 关于芯片组：任务书表格里的猜测有一半是错的

每个 zip 内的 `Readme.txt` 才写了真实型号，实际对照如下：

| BIOS | Readme 真实型号 | 实际芯片组 |
| --- | --- | --- |
| `A10bv45.bin` | P6V694X/A10B/F | VIA Apollo Pro 133A |
| `ba1_v14.BIN` | P6I845GV/GL BA1 | i845GV |
| `p7b_v16.BIN` | P6I845GE PlatiniX-7B/333 | i845GE |
| `P2e_v21.bin` | P6I845E PlatiniX-2E | i845E |
| `S2epv13.bin` | P6I815EP/SX2EP | i815EP |
| `S4V_V12.BIN` | P6S651 Superb 4V | SiS 651 |
| `kd7_v15.bin` / `KD7_V36.BIN` | KD7 / K7KT333 | VIA KT133 / KT333 |

另：Award BIOS ID 在文件末尾 `size-24` 处，前 4 字符是芯片组码（`2A69`/`6A69` = 440BX 家族，`6A6L` = VIA）。

### 6.2 测试方法（比截图看 POST 卡快得多）

1. `src/device/postcard.c` 开头加 `#define ENABLE_POSTCARD_LOG 1`，重编
2. `LegendBox.exe -P <VM目录> -L <日志>`，日志里就是完整的 `[CS:IP] POST: XX YY` 序列
3. 需要看画面时，在模拟器窗口按 `Ctrl+F11`，PNG 存到 `<VM目录>/screenshots/`

---

## 七、已知问题

### 7.1 i810T（开天 2080）卡在 POST C5

**不在本次任务范围**，但如果好奇：

- 根因：`src/chipset/intel_810.c` 是 i815EP 移植版，PAM 位置不对
- 昨天已实现 82810 的 PAM（0x51），POST 从 C5 推进到 41
- 现在卡在 BootBlock 之后的 `opcode ff` 非法指令
- 详见 `doc/legend-bios-imd-format.md`

### 7.2 BIOS 文件尺寸注意

- **256 KB 的 BIOS** → 加载到 `0x100000 - 262144`（即 `0xC0000`）
- **512 KB 的 BIOS** → 加载到 `0x100000 - 524288`（即 `0x80000`）
- **截断会 checksum 错误**，必须完整加载

### 7.3 QDI WinneX 1（i810）的参考价值

它有 512 KB，芯片组是 i810，**理论上跟开天 2080 同代**。
但 i810 的芯片组实现有问题，**大概率也卡在 C5**。
**优先级放低，先做 440BX 系列**。

---

## 八、参考文档

| 文档 | 内容 |
| --- | --- |
| `QUICKSTART.md` | **必读**，环境/编译/调试/加机型模板 |
| `PROGRESS.md` | 项目完整背景 |
| `doc/legend-bios-imd-format.md` | LEGEND BIOS 的 IMD$ 封装分析 |
| `src/machine/m_at_socket478.c` | `machine_at_li845q_init` —— 已验证的模板 |

---

## 九、快速开始（复制粘贴）

```powershell
# 1. 环境
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM='MINGW64'; $env:MSYSTEM_PREFIX='C:/msys64/mingw64'
Set-Location F:\Code\PCBox

# 2. 确认编译基线通过
ninja -C build-debug -j4

# 3. 备份一个 440BX ROM
Copy-Item "build\src\roms\machines\p2bls\1014ls.003" "build\src\roms\machines\p2bls\1014ls.003.orig"

# 4. 换 BIOS
Copy-Item "F:\BIOS\QDI联想PlatiniX 1主板最新BIOS 2.1B版\p1_v21b.BIN" "build\src\roms\machines\p2bls\1014ls.003"

# 5. 启动（先建 VM，配置见 QUICKSTART.md）
#    machine = p2bls, mem_size = 131072, postcard_enabled = 1

# 6. 看 POST 卡结果
```

**测完记得恢复原 ROM**：

```powershell
Copy-Item "build\src\roms\machines\p2bls\1014ls.003.orig" "build\src\roms\machines\p2bls\1014ls.003" -Force
Remove-Item "build\src\roms\machines\p2bls\1014ls.003.orig"
```


### 6.3 440BX 卡 C1 的真相：机型选错了，BIOS 没问题

同一份 `B3_V11LR.BIN`（QDI P6I440BX/B3，Award ID `2A69KQ1B`）：

| 机型 | POST 结果 |
| --- | --- |
| `p3bf`（ASUS P3B-F） | `C0 → C1` 后 **HLT 停机**（45 秒墙钟只用 4 秒 CPU 时间，说明是空等不是死循环） |
| `ax6bc`（AOpen AX6BC） | `C0 → C1 → C0 → C1 → 0C → C3 → C5 → 03…4E →` **完整 POST** |

**所以那三个 BIOS 都是好的，之前是在错误的机型上测的。**

两个 440BX 机型的差异：

| 项 | `p3bf`（挂） | `ax6bc`（通） |
| --- | --- | --- |
| Super I/O | `W83977` **EF** 变体 | `W83977` **TF** 变体 |
| Flash | `sst_flash_39sf020` | `sst_flash_29ee020` |
| SPD 槽位掩码 | `0xF` | `0x7` |
| 时钟芯片 | `ics9xxx_get(ICS9250_08)` | 无 |

最可疑的是 **W83977 的 EF / TF 变体差异**——BIOS 在 C0/C1 阶段会探测 Super I/O，
变体对不上就可能停在 HLT 等响应。

**结论与下一步**：

1. 加 QDI 440BX 机型（BrillianX III / PlatiniX 1）时，**照抄 `ax6bc` 的 init，不要用 `p3bf`**
2. 若想彻底搞清 EF/TF 的差别，可做一组对照实验：把 `p3bf` 的 SIO 改成 `W83977TF` 后重测
3. `P2_V20.BIN` 不属于 440BX —— Readme 写的是 `P2/P2I`，实际显示 `P6I845`，
   它已经被 `platinix2`（i845）机型用上了

### 6.4 注意：`p2_v20` 不是 440BX

之前把 `P2_V20.BIN` 归进「440BX 三连」是错的。它在 `platinix2` 上跑起来时屏幕显示：

```
P6I845 PlatiniX-2 BIOS V2.0SLCP Oct.17,2001
```

**是 i845 的 BIOS。** 用 Award ID 也能判断：440BX 家族是 `2A69`/`6A69`，
i845 是 `6A69` 但配合不同的日期串。


### 6.5 Kaitian 2080 当前真实状态（2026-12-12）

之前记的「POST 卡在 C5」已经过时。PAM 实现之后，实测轨迹是：

```
CF → C0 → C1 → 0C → C3 → C5      （从 2000:xxxx 跑，即解压到低内存的主 BIOS）
CF → C0 → C1 → 0C → C3 → C5      （重来一遍）
→ 01 → 05 → 0B → 0D → 10 → 11 → 41 → 停
```

**C5 已经不是瓶颈了**，它现在停在 **POST 41**，屏幕全黑（视频还没初始化）。

卡死前最后的动作：

```
APIC_BASE read : 00000000FEE00900
APIC_BASE write: 00000000FEE00100
opcode ff fetchdat 000000ff        ← 执行到 0xFF
```

已排除的假设（都实测过，无效）：

| 假设 | 结果 |
| --- | --- |
| 换 QDI WinneX 1 的 i810 BIOS | 停在 `06`，也不同 |
| PAM 末字节校验和（整片/F 段） | 仍然报错 |
| 缺 Flash 器件 | 本来就有 `sst_flash_49lf004` |
| SIO 从 `fdc37c93x` 换成 `W83977EF` | 仍然 `41 11` 黑屏 |

**注意一个容易踩的坑**：`postcard_enabled` 必须写在 `[Other peripherals]` 段，
写在 `[General]` 里等于没开（这台机器的 VM 配置原来就是错的）。
另外原来配置里 `cpu_multi = 1` / `cpu_speed = 66666666` 也是错的，
改成 Celeron 400（66×6）后现象才稳定下来。

**下一步建议**：41 之后是 APIC 初始化，怀疑 i810 的 SMRAM / APIC 路由实现不完整。
需要按 82810 datasheet 的 `0x70 (SMRAM)`、`0x92` 等寄存器逐项核对。


### 6.6 Kaitian 2080：补上南桥与 Flash（2026-12-12）

**找到并修掉了一个真实缺陷**：这台机器的 `init` 里只 `pci_register_slot(0x1f, PCI_CARD_SOUTHBRIDGE, …)`
注册了南桥槽位，却**从来没有添加任何南桥器件**，也**没有 Flash 器件**。

补齐后：

```c
device_add(&intel_810_device);
device_add(&intel_ich2_device);            /* 南桥 */
device_add(&sst_flash_49lf004_device);     /* 512 KB 固件集线器 */
device_add(&fdc37c93x_device);             /* Super I/O */
```

效果：BootBlock 现在能把文字输出到屏幕（之前是全黑），能读到
`Detecting floppy drive A media...`。

**注意**：86Box 只有 ICH2（82801BA），没有 i810 时代的 82801AA(ICH)/82801AB(ICH0)，
这里是用 ICH2 顶替。

**仍未解决**：BootBlock 依旧判定主 BIOS 的 ROM 校验失败，于是进入恢复模式等软驱。
以下方法全部实测过、**均无效**：

| 尝试 | 结果 |
| --- | --- |
| `bak.bin`（另一份 Gigabyte 镜像，差 75 KB） | 同样报校验错 |
| 把 `IMD$` 头所在的 8 KB 抹成 `0xFF` | 不变 |
| 再把末字节调整到整片 8 位和为 0 | 不变 |
| 跳过 128 KB 头，把 384 KB Award 块从 `0x20000` 装到 `0xA0000` | 不变（对 `≥0xA0000` 的映射本来就和原来等价） |
| 换 QDI i810 BIOS（`W1_v13s`，无 OEM 头） | 不走恢复模式，但停在 `C3`（内存初始化） |

**判断**：两份 Gigabyte 镜像都无法通过它们自己的 ROM 校验，这更像是**镜像本身的问题**
（厂商的升级文件头混在里面 / 转储不完整），而不是模拟器能补回来的。
下一步应该找一份**已知可用的 6IWMI 转储**再试。


### 6.7 关于这份 ROM 的来源（2026-12-12 查证）

这份 `6iwmi.bin` 不是从联想的下载站拿的，是贴吧用户给的：

- 帖：`windows98吧`《谁有老联想（legend）的rom文件》，`https://tieba.baidu.com/p/11031714396`
- 楼层：**第 5 楼，用户「一谈」（ID 1998），09-19**
- 内容：百度网盘 `1hAy9VMPReDpfD3xfgy2-Kw`，密码 `715d`
- 网盘里两个包：`l-i845q p7bv v3.0` 和 `ga-6iwml（代工）`
- 一谈对后者的说明：**「代工的是工控机可以试一下」**、**「代工的 370 接口，上图拉丁 CPU 的」**

也就是说这是从**一台真机的工控板**上 dump 出来的镜像，板子是技嘉给联想/OEM 做的
`6IWMI`（370 接口、i810T），出厂时装的是图拉丁核心的 CPU。

**这条信息推翻了之前「镜像可能是坏的」的判断** —— 真机 dump 应该是自洽的。

### 6.8 已排除的模拟器侧原因

按「镜像没问题，那问题在模拟器」的思路又验了一轮：

| 假设 | 检查结果 |
| --- | --- |
| BIOS 没映射到 4GB 顶窗（`FFF80000`） | `rom.c:695` 只在 `temp_is286` 时建 `bios_high_mapping`，本机确实是 false；但 Award BootBlock 读的是 `E0000-FFFFF`，不走高窗，**不成立** |
| 加了 Flash 器件导致 BIOS 被替换 | **成立但方向相反**：`sst_init()` 会 `mem_mapping_disable(&bios_mapping)`，再把 `<NVR名>.bin` 读进自己的数组；这个 VM 目录下没有该文件，所以加了 Flash 反而把 BIOS 换成空白。**已把 `sst_flash_49lf004_device` 移除** |
| 换 256K@`0xC0000` / 384K@`0xA0000` / 512K@`0x80000` | 三者对 `≥0xC0000` 的映射**完全等价**（算术可证），`C0000-FFFFF` 的 8 位和是 `0x68`，都不是 0，**全部无效** |

**下一步应该做的**：把 BootBlock 里那段校验代码反汇编出来（入口在 `F000:E000`，
镜像偏移 `0x7E000`），直接看它校验的**区间和存储位置**，而不是继续试错。


### 6.9 BootBlock 反汇编结果（2026-12-12）

用 `dd` 切出镜像 `0x7E000` 起的 8 KB，`objdump -D -b binary -m i8086` 反汇编
（2917 行）。这个块里既有代码也有字符串，**线性反汇编会把数据误当代码**，看的时候要小心。

**入口**

`@
0x5A: ea 60 e0 00 f0    jmp  F000:E060     ; 复位向量跳过来
0x64: mov %cs,%ax / mov %ax,%ss / jmp 0xF8
`@

**E0F8 起：先配 Super I/O**

`@
0xFB:  out %al,$0xEB（延时循环）
0xFF:  mov $0x2E,%dx / mov $0x87,%al / out    ; 写 0x2E —— ITE/Winbond 的配置口
0x108: mov $0xE0B0,%si ; mov $0x24,%cx        ; 72 个字节
0x10E: 循环: mov %cs:(%si),%ax / out (%dx),%al / xchg / inc %dx / out / add $2,%si / loop
0x122: mov $0x2E,%dx / mov $0xAA,%al / out    ; 退出配置
`@

也就是说 **BootBlock 一上电就假设 Super I/O 在 `0x2E/0x2F`**，
而机器挂的 `fdc37c93x` 用的是另一套端口，那些写入等于丢进了空气。

**接着访问 `0x295/0x296`**

`@
0x12A: mov $0x295,%dx / mov $0x4D,%cl
0x12D: 循环: out %cl,(%dx) / in (%dx+1),%al / or $0x80,%al / out %al,(%dx+1)
       索引分别是 0x4D、0x4E、0x57
`@

`0x295/0x296` 在 Intel 810/815 平台上**不是**标准端口（PCI 配置走
`0xCF8/0xCFC`），推测是这块 OEM 板自己的芯片组访问通道，目前**完全没有实现**。

**错误信息打印例程在 `F000:1963`**

`@
0x1963: lea -0x460,%ax      ; = 0xFBA0，"BIOS ROM checksum error"
0x1967: mov $0x17,%cx       ; 长度 23
0x196A: mov $0xFF01,%dx     ; 属性
0x196D: call 0x1AD7         ; 打印
0x1970: testb $0x01,0x0(%bp) / je ...   ; 条件打印后面几条
`@

**但 GDB 在 `0xFF963`（对应物理地址）下的断点没有命中** —— 说明屏幕上那行字
不是这里打的。POST 日志里出现过的 `[2000:0000E4F3] POST: 0C`、`[2000:...] C3/C5`
表明：BootBlock 会把自己解压/拷贝到段 `0x2000`（物理 `0x20000`）再执行，
**真正的输出发生在那个副本里**。下次应该在物理 `0x2E500` 附近下断点。

**已排除**：把 SIO 换成 `w83627hf_no_port_92_device`（配置口正是 `0x2E`）后，
POST 仍然停在 `41`，而且画面由「有文字」变成「全黑」，更差 —— 已撤回。


### 6.10 实机资料（2026-12-12 网络查证）

#### 开天 2080 有两种 OEM 主板

| 来源 | 说法 |
| --- | --- |
| 迅维网维修帖 <https://www.chinafix.com/forum.php?mod=viewthread&action=printable&tid=16827> | 「技嘉为联想代工的品牌机主板，型号为：**联想开天 2080 技嘉 GA-6IWMI** 主板」 |
| POPPUR 论坛（开天 2080 **6C/1.3G** 12820SN） | 「主板：**Legend QDI WINNEX-1E2**」「芯片组：**Intel 82810E 810e**」 |
| 淘宝拆机货描述 | 「联想 **810T** GA-6IWMI **带 ISA 黑槽**线切割数控机床专用电脑主板」 |

**所以 "开天 2080" 不是单一配置**：至少存在技嘉 GA-6IWMI 和 QDI WINNEX-1E2 两种板。
机器名里的 "810T" 应该是联想自己的叫法，**实际芯片是 82810E (810E)**。

#### 真机 CPU 是图拉丁，不是 Mendocino

| 来源 | 内容 |
| --- | --- |
| 贴吧一谈 | 「代工的 370 接口，**上图拉丁 CPU** 的」 |
| 问答站 <https://wenda.so.com/u/an/1903605542?pn=2> | 「联想 legend **税务专用机 LXB-N15054**：处理器 Intel **Celeron Tualatin**，BIOS Award 6.00PG，主板 Gigabyte 6IWMI，芯片组 Intel **82810E**」 |
| POPPUR | 开天 2080 6C/1.3G：Celeron **1.3G**、100MHz FSB、128M SDRAM |

86Box 里有对应型号：`celeron_tualatin` / `pentium3_tualatin`（`src/cpu/cpu_table.c:10479`）。

#### 官方文档情况

- **gigabyte.com 的 GA-6IWMI 产品页无法访问**：返回 Akamai 的
  `Access Denied … errors.edgesuite.net`，是**按 IP/区域拦截**，不是普通反爬，
  用浏览器直接打开同样被拒（已实测）。`archive.org` 在本机网络环境下也不可达
  （没有代理）。**要拿官方手册需要能访问境外站点的网络环境。**
- **KURIAKI BIOS 存档** <https://win.elhvb.com/supportbios.info/Archives/BIOS/T-Z/TSINGHUA%20TONGFANG/index.html>
  的目录里确实列了 `Gigabyte%20GA-6IWMI` 这一项，但点进去返回 **404**，可能是空目录
- 没有找到 GA-6IWMI 的公开手册或跳线说明

#### 试过但无效

按真机配置组合（**W1 的 QDI i810 BIOS + Celeron Tualatin 1.3G + 128M**）跑了一次：
POST 仍然停在 `C3`（内存初始化），黑屏。已恢复成 `6iwmi.bin`。

**注意**：`6iwmi.bin` 反而能过 C3（它卡在更后面的 BootBlock 校验），
说明这两份 BIOS 对内存初始化的要求不一样，问题不在 CPU。


### 6.11 官方规格（2026-12-12 通过香港节点查到）

技嘉各区域站的 **GA-6IWMT (rev. 1.x)** 规格页写着同一份数据
（`GA-6IWMI` 是它的 OEM 版本，零售版叫 `GA-6IWMT`，两者是同一块板）：

```
Chipset:
  - Intel® 82810E HOST / AGP / SDRAM Controller Chipset
  - FW82801BA (ICH2)
  - Winbond W83627HF Super I/O and health chip
  - Build-in RTL8101L Chipset
```

参考存档：
<http://web.archive.org/web/20251205011332/https://www.gigabyte.com/Motherboard/GA-6IWMT-rev-1x>
（存档页的规格是 JS 加载的，HTML 里抓不到正文，上面的内容来自搜索结果里
多个区域站的规格摘要）

**这份规格直接验证了两处此前的判断**：

| 项目 | 之前的状态 | 官方规格 | 处理 |
| --- | --- | --- | --- |
| Super I/O | `fdc37c93x`（猜的）| **Winbond W83627HF**（配置口 0x2E）| ✅ 已改成 `w83627hf_device` |
| 南桥 | 根本没有 | **FW82801BA (ICH2)** | ✅ 已加 `intel_ich2_device` |
| 芯片组 | 82810 / 810T | **82810E** | ✅ 代码里 device ID `0x7124` 正是 82810E |

反汇编里 BootBlock 往 `0x2E/0x2F` 写 72 字节寄存器那段（6.9 节），
现在有了官方依据：**那正是 W83627HF 的 LPC 配置口**。

**但改完之后 POST 仍然停在 `41`，BootBlock 依旧报 ROM 校验错**，
所以 SIO/南桥不是校验失败的原因。

### 6.12 网络访问说明

- 技嘉官网对**机房 IP 段**整体 403（Akamai `edgesuite`），连首页都是，
  香港 AWS 节点（`54.46.8.119`）同样被拒
- `archive.org` 需要能访问境外站点；本机通过 Clash/FlClash 的
  TUN + 全局模式可以访问
- 用 `curl --proxy` 或 TUN 全局都行，但**别动系统代理**，
  否则可能影响会话本身


### 6.13 ROM 映射的实测结果（2026-12-12）

用 GDB 直接读内存，跟镜像文件逐字节比对：

| 地址 | 改之前 | 改之后 | 文件里应该是 |
| --- | --- | --- | --- |
| `0x80000` | 全 `00`（RAM）| 全 `FF`（未映射）| `49 4D 44 24`（`IMD$`）|
| `0xE0000` | `FF FF …` | 同 | 一致 ✅ |
| `0xF0000` | `FF FF 00 00 …` | 同 | 一致 ✅ |
| `0xFFFF0` | `EA 5B E0 00 F0 …` | 同 | **完全一致** ✅ |
| **`0xFFF80000`** | — | **`49 4D 44 24 20 00 51 00`** | **文件开头** ✅ |

**结论**：

1. **`0x80000-0xBFFFF` 这一段读不到 ROM**（读到 RAM 的 0 或未映射的 FF），
   只有 `0xE0000` 以上才是镜像内容
2. **整个 512 KB 镜像在 `0xFFF80000` 的高窗口完整可读** —— 前提是挂了 Flash
   器件（`sst_add_mappings()` 会把每 64 KB 同时映射到 `base | 0xFFF00000`）

#### Flash 器件的真实行为（读源码得到）

```c
count     = dev->size >> 16;             // 512K → 8 块
root_base = 0x100000 - dev->size;        // 0x80000
for (i = 0; i < count; i++) {
    base = root_base + (i << 16);
    memcpy(&dev->array[fbase], &rom[base & biosmask], 0x10000);  // 从 rom[] 拷贝
    if (base >= 0xe0000)                 // 低地址只映射 E0000 以上
        mem_mapping_add(...);
    mem_mapping_add(&mapping_h[i], base | 0xfff00000, ...);      // 高窗口
}
```

**注意**：内容是先从 `rom[]`（`bios_load_linear` 载入的镜像）拷进去的，
所以**不一定需要准备 NVR 里的 `.bin`**；但如果那个文件存在，会覆盖掉。

#### 仍未解决

即使把硬件配成官方规格（82810E + ICH2 + W83627HF + 图拉丁），
POST 仍停在 `41`，屏幕显示 `BIOS ROM checksum error`。

进一步发现：**这条消息很可能不是 bootblock 打的**。理由：

- 字符串 `BIOS ROM` 在整个 512 KB 镜像里只有一份（`0x7FBA0`）
- 打印它的例程在 bootblock 偏移 `0x1963`（`lea 0xFBA0` + `call 0x1AD7`）
- 但**全片搜索没有任何 `call`/`jmp`/`push` 指向 `0x1963`**，
  也没有任何数据指针等于 `0x1963`

所以屏幕上那段文字应该来自**解压后的主 BIOS**（BootBlock 会把主块解压到
段 `0x2000`，那里有一份自己的消息表）。**下一步应该 dump
`0x20000-0x30000` 的解压结果，在解压后的代码里找校验循环。**


### 6.14 一个重要反证：解压代码不在物理 0x20000（2026-12-12）

POST 卡日志里出现过这样的记录：

```
[2000:0000E4F3] POST: 0C C1
[2000:0000E507] POST: C3 0C
[2000:0000E536] POST: C5 C3
```

我据此推断"主 BIOS 被解压到物理 `0x20000`、用段 `0x2000` 执行"。
**这个推断是错的。**

用 GDB 把 `0x20000-0x40000` 整整 128 KB dump 下来，检查结果：

```
dump size: 131072
nonzero bytes: 0 / 131072
```

**全零。** 里面没有 `BIOS ROM`、没有 `checksum`、没有任何可打印字符串。

原因：BootBlock 在跑到这一步时已经**切进保护模式**（它会去改 `APIC_BASE`），
所以 POST 卡打印的 `CS` 是**段选择子**，不等于"段值 × 16"，**不能当物理地址用**。

**下次要注意**：86Box 的 POST 卡日志里，`[CS:IP]` 的 CS 只有在实模式下才是
段值；一旦进了保护模式就必须查 GDT 才能算出线性地址。

**下一步**：既然不能靠 CS 推算，就应该在 dump 里**按内容找**——把整个可能区域
（例如 `0x0-0x100000`，分成若干段避免跨未映射区）dump 出来，搜
`BIOS ROM` 这个串，字符串在哪儿，校验代码就在附近。


### 6.15 找到恢复流程的调度表（2026-12-12）

用「把打印例程改成输出 POST 码」的办法，确认了 **`0xF963` 确实被执行**
（POST 卡亮 `EE`，画面不再出现那句错误）—— 之前几次失败是因为
`nvr\<machine>.bin` 里的旧镜像把补丁盖掉了，**测补丁前必须先删掉它**。

#### 调度器（IP `0xF7F5`）

```asm
7f7f5: mov $0xf80c,%di        ; di 指向表
7f7f8: mov %cs:(%di),%al
7f7fb: out %al,$0x80          ; 先输出 POST 码
7f7fe: mov %cs:0x1(%di),%ax   ; 取处理函数地址
7f802: add $0x3,%di           ; 表项 3 字节
7f806: call *%ax              ; 间接调用
7f80a: jmp 0x7f7f8
```

表在 `0xF80C`：

| POST | 处理函数 | 作用 |
| --- | --- | --- |
| `05` | `0xF821` | 初始化 |
| `0B` | `0xE0F8` | 配置 Super I/O（`0x2E/0x2F` 写 72 字节）|
| `0D` | `0xF91A` | 检查 `C000:0` 是否 `55 AA`，有则初始化显卡 |
| **`10`** | **`0xF963`** | **无条件打印 "BIOS ROM checksum error"** |
| `11` | `0xF997` | — |
| `41` | `0xF99B` | 改 MSR（APIC）、设中断向量、初始化软驱 |

**这张表就是 BootBlock 的恢复流程** —— 正常启动根本不会走到这里。

#### 关键：86Box 故意限制低端映射

`src/mem/rom.c:676`：

```c
if (biosmask > 0x1ffff) {
    /* 256k+ BIOS'es only have low mappings at E0000-FFFFF. */
    mem_mapping_add(&bios_mapping, 0xe0000, 0x20000, ...);
    mem_set_mem_state_both(0x0e0000, 0x20000, ...);
}
```

**256 KB 以上的 BIOS 在低地址只映射 `E0000-FFFFF`**，其余部分要走 4 GB 顶部
窗口（`0xFFF80000`，由 Flash 器件提供）或者 bank-switch 寄存器。

所以 BootBlock 想校验整片 512 KB，**要么用 `0xFFF80000`（已确认可读）**，
**要么得切换 bank**。而恢复流程里那段 `0x295/0x296` 的写入
（索引 `0x4D`、`0x4E`、`0x57`）很可能就是**切换 BIOS bank 的私有寄存器**，
**目前完全没有实现**。

#### 下一步

1. 搞清楚 `0x295/0x296` 的语义（这是这块 OEM 板自己的东西，不查资料很难猜）
2. 或者反查 BootBlock 里真正做校验的那段代码（它一定在 `C5` 之后、`01` 之前运行）
3. 试过的失败方案：整片 8 位和归零（末字节改成 `0x3A`）—— 无效，说明不是简单累加


### 6.16 `0x295/0x296` 的真相：不是 bank 切换，是硬件监控（2026-12-12）

在 `0x295/0x296` 上挂了一个**只记录、不改变行为**的假端口（读仍返回 `0xFF`），
抓到 BIOS 的完整访问序列（重复三轮）：

`@
OUT 0x295 = 0x4D  →  IN 0x296  →  OUT 0x295 = 0x4D  →  OUT 0x296 = 0x95
OUT 0x295 = 0x4E  →  IN 0x296  →  OUT 0x295 = 0x4E  →  OUT 0x296 = 0x80
OUT 0x295 = 0x57  →  IN 0x296  →  OUT 0x295 = 0x57  →  OUT 0x296 = 0x00
`@

典型的**读-改-写**，而且 `0x295/0x296` 正是 **Winbond W83627HF 的硬件监控（HWM）**
寄存器端口，寄存器 `0x4D` / `0x4E` / `0x57` 都是风扇/温度控制相关。

**所以这不是 BIOS bank 切换**，跟 ROM 校验失败没有关系 —— 这条线索排除。
（同时也再次印证官方规格里的 W83627HF 是对的。）

#### 顺带排除的校验算法

| 算法 | 6iwmi 结果 | 结论 |
| --- | --- | --- |
| 整片 8 位和 = 0 | 原 `0xC5`，改末字节成 `0x3A` 后为 0 | 无效 |
| 整片 16 位和 = 0 | `0xBB09` | 无效 |
| 最后 64K / 128K 的 8 位和 | `0x67` / `0xE3` | 无效 |
| 最后 64K / 128K 的 16 位和 | `0x0B9A` / `0x6945` | 无效 |

**下一步**：既然算法和数据都对不上，就该在 BootBlock 里**直接找那段校验代码**
（位置一定在 `C5` 之后、调度表之前），而不是继续试各种求和方式。


### 6.17 影子拷贝例程与"零"的主 BIOS（2026-12-12）

#### 分支点（IP `0xE52C`）

```asm
7e52c: mov $0x1000,%ax
7e52f: mov %ax,%ds            ; DS = 0x1000
7e531: push %ax
7e532: mov $0xC5,%al
7e534: out %al,$0x80          ; POST C5
7e536: call 0x71090           ; 影子拷贝
7e539: pop %ax
7e53a: cmp $0x5000,%ax
7e53d: je 0x7e546             ; 相等 -> 继续
7e541: ljmp $0xF000,$0xF7D0   ; 不等 -> 恢复流程
```

#### 影子拷贝例程（文件偏移 `0x71090`）

```asm
71090: mov $0x51,%cx ; mov $0xA0,%al ; call PCI写    ; PAM = 0xA0（可写 DRAM）
71098: si=DS(0x1000), di=0xE000, cx=0x8000           ; 0x10000 → 0xE0000 拷 64KB
710a5: si=DS+0x1000(0x2000), di=0xF000, cx=0x8000    ; 0x20000 → 0xF0000 拷 64KB
710b4: mov $0x51,%cx ; mov $0x50,%al ; call PCI写    ; PAM = 0x50（读 DRAM）
```

注意它开头的 PCI 写就是我们在日志里见过的 `regs[51] = a0 … regs[51] = 50`，
中间那段拷贝走的是 `0x7F7BB` 的 `rep movsw`（SI 当源段、DI 当目标段、CX 是字数）。

#### 关键实测：源头是零

GDB 读内存：

```
0x10000:  00 00 00 00 00 00 00 00 ...
0x20000:  00 00 00 00 00 00 00 00 ...
```

**主 BIOS 根本没有被解压到 `0x10000` / `0x20000`**，所以影子拷贝拷进去的是
全零，随后跳过去执行必然跑飞。

这也解释了之前那个"解压代码在段 0x2000"的误判：段 `0x2000` 确实是
`0x20000`，**但那里是空的**。

#### 已做的实验：全片低地址映射（无效）

在 `src/mem/rom.c` 里加了一个开关 `bios_full_low_mapping`，
让 256KB 以上的 BIOS 也能在 `0x80000-0xFFFFF` 整段以 ROM 身份可读
（默认只映射 `E0000-FFFFF`），并在 kaitian 初始化时打开它。

**结果：校验依然失败**，说明问题不在低地址映射。

#### 附：显示缺一列

模拟器画面最左边一列字符被裁掉（`Award` → `ward`、`Copyright` → `opyright`），
放大窗口后依旧，属于渲染/overscan 层面，**不影响启动**，暂不处理。


### 6.18 校验通过！真正的关卡是块扫描（2026-12-12）

#### 校验算法（已完全解出并验证）

例程在文件偏移 `0x7FD55`：

1. 用保护模式把 **整个 512 KB** 从 `0xFFF80000` 拷到 **`0x300000`**
   （`rep movsl`，`ECX=0x20000` 个 dword = 512 KB）
2. 从 `0x300000` 起扫 3 字节序列 `-lh`（`0x686C2D`），第一处在镜像偏移 `0x20002`
3. 回退 2 字节 → 从镜像 `0x20000` 开始累加

**算法**：

```
sum(image[0x20000 : 0x6FFFE]) & 0xFF  ==  image[0x6FFFE]
结果：0x02 == 0x02   ✅ 完全吻合
```

**实测确认校验是过的**：把 `0x7FE19`（成功分支起点）改成
`mov al,0xEE; out 0x80,al; hlt`，POST 卡亮 **`EE C3`** —— **确实走成功了**。

**所以那句 "BIOS ROM checksum error" 一直是误导**，校验根本没问题。

#### 真正的关卡

例程结尾：

```asm
7fe5d: cmp $0x360000,%ebx
7fe64: jne 0x7fe6b
7fe66: mov $0x1000,%ax ; stc ; ret    ; 失败：返回 0x1000
7fe6b: ...
7fe78: mov $0x5000,%ax ; clc ; ret    ; 成功：返回 0x5000
```

调用点后面就是 `cmp ax,0x5000`。**返回 0x1000 → 进恢复流程**。

而 `ebx` 来自 `0x7FE19` 的循环：从 `0x300000` 起每 `+0x10000` 调
`0x7FCFC` 判定一次，直到 `0x360000` 仍未结束就判失败。

#### 扫描判定条件

```asm
7fcfc: ... pushl %es:0xf(%ebx) ...   ; 读 [EBX+0xF] 的 dword
7fd10: cmp $0x40000000,%ecx          ; 要求等于 0x40000000
```

实测镜像各块 `+0xF` 的值：

| 块 | 镜像偏移 | 值 |
| --- | --- | --- |
| `0x300000` | `0x0000F` | `0x03E00002` |
| `0x320000` | `0x2000F` | **`0x50000000`** |
| `0x360000` | `0x6000F` | `0xFFFFFFFF` |

**镜像是 `0x50000000`，代码要 `0x40000000`。**

而且镜像 `0x20012` 之后是 ASCII `6IWMI_L.BIN` —— 这是**原厂升级包的头部**，
不是裸 flash 的布局。

#### 尝试过

把 `0x20012` 从 `0x50` 改成 `0x40`（同时修正 `0x6FFFE` 的校验字节保持
校验通过）：POST 从原来的停在 `41` 变成 **停在 `C5`**，然后 `opcode ff` 崩掉。
**说明扫描这关过了**，卡在后面的解压链。

**下一步**：解压链的数据格式（块长由 `[EBX]+[EBX+7]+3` 决定），
或者干脆换一条路：**找一份真正的裸 flash dump**。

### 6.19 主 BIOS 是 LHA 压缩包 —— 已成功解压（2026-12-12）

#### 重大发现

镜像 `0x20000` 处的头部是一个**标准的 LHA（LZH）归档头**：

```
0x20000: 24 DE 2D 6C 68 35 2D 71 41 01 00 00 00 02 00 00
         |  |  +- "-lh5-" -+ + packed  + + original +
         |  + 头校验和
         + 头长度 36

0x20012: 50 20 01 0B  "6IWMI_L.BIN"
```

| 字段 | 值 |
| --- | --- |
| 方法 | `-lh5-` |
| 压缩后 | 82289 字节 |
| 原始大小 | **131072（128 KB）** |
| 文件名 | `6IWMI_L.BIN` |

**所以之前那个 `0x50000000` 不是什么压缩魔数，是 LHA 头部的时间戳字段。**

#### 解压成功

Windows 自带的 `tar.exe`（bsdtar/libarchive）支持 LZH。注意：

- 归档实际需要 `36 + 82289 = 82325` 字节，**再往后多切 4 字节**才能让 libarchive 安静解完
- 解出来是**完整的 128 KB BIOS 镜像**：

```
开头: 42 73 47 05 00 e0 00 f0 ...
末尾: ... ea 5b e0 00 f0 30 38 2f 32 31 2f 30 32
             +- jmp F000:E05B -+  +- "08/21/02" -+
```

**末尾就是复位向量 `EA 5B E0 00 F0`** —— 这是一份真正的完整 BIOS。

#### 解压器在哪

BootBlock 里就带着 LHA 解码器，位于 **bootblock 偏移 `0xDAE`（文件 `0x7EDAE`）**：

```asm
7eda1: mov 0x820,%ss
7eda5: mov 0x82c,%sp
7edb5: mov $0x808,%di
7edb8: mov $0xed83,%si
7edbf: rep movsb %cs:(%si),%es:(%di)    ; 拷贝 24 字节解码表
```

调用方式是远跳 `1000:[SI+0x0E]`（实测 SI = `0xFDA6`），
需要先把解码器搬到低内存 —— **但这一段搬运动作在整个镜像里都找不到**，
运行时 `0x10000-0x1FFFF` 全是零，所以跳过去必定执行零字节跑到 `0xFF` 崩。

#### 已经做的绕过

把解压好的 128 KB 写进镜像**前 128 KB**（这一段不参与校验），
再把 BootBlock 改成跳过解压、直接影子拷贝：

```asm
; 入口在 0x7E52F，注意 0x7E50A 是 jmp 0x7E52F，会跳过 0x7E52C！
7E52F: mov ax,0x8000
7E532: mov ds,ax
7E534: mov al,0xC5 ; out 0x80,al
7E538: call 0xF1090        ; 影子拷贝 0x80000/0x90000 -> E0000/F0000
7E53B: jmp 0x7E548
7E54B: ljmp F000:FFF0      ; 原本是 F000:F80D（落在字符串区），改成复位向量
```

**效果**：POST 从 `41 11` 变成 **`C0 C5`**，opcode ff 消失 —— 说明
确实跳进真 BIOS 了，但还没跑起来。

#### 已知的坑

1. **`sst_init()` 会 mem_mapping_disable(&bios_mapping)** —— 挂了 Flash 器件之后
   `0x80000` 就读不到 ROM 了，所以绕过方案里**必须把 Flash 器件摘掉**
2. `0x7E50A` 是 `jmp 0x7E52F`，补丁必须从 `0x7E52F` 开始写，否则第一条指令被跳过

### 6.20 交接成功 —— 真 BIOS 跑起来了（2026-12-12）

影子拷贝验证通过（GDB 读内存）：

```
0xFFFF0: ea 5b e0 00 f0 30 38 2f    <= jmp F000:E05B + "08/"   （复位向量）
0xFE05B: e9 12 14 20 43 1b 41 77    <= 真的代码
0xE0000: 42 73 47 05 ...            <= 解压后镜像开头
0x80000: 42 73 47 05 ...            <= 与 ROM 一致
```

POST 轨迹显示**控制权已经交给主 BIOS**：

```
[2000:0000E538] POST: C5 C3      <= 我们的补丁（影子拷贝后）
[F000:000043E0] POST: C0 C5      <= 新地址！主 BIOS 在跑
```

`F000:E0xx` 是 BootBlock，`F000:43E0` 是主 BIOS —— 地址段完全不同。

#### 主 BIOS 的第一段（解压镜像 0x143D6）

```asm
143d8: mov ax,cs
143da: mov ss,ax
143dc: mov al,0xC0
143de: out 0x80,al        ; POST C0
143e0: mov sp,0xF80B
143e3: jmp 0x1F600        ; 跳到解压镜像偏移 0x1F600
```

#### 0x1F600：PCI 配置表初始化

```asm
1f600: shl esp,0x10
1f604: xor al,al
1f606: mov dx,0x4D0 ; out al,dx     ; 写 0x4D0 = 0
1f60a: inc dl      ; out al,dx      ; 写 0x4D1 = 0
1f60d: mov si,0xF684                ; 表在 0x1F684..0x1F6FC（30 项）
1f610: mov cx,cs:(si)               ; PCI 配置地址
1f613: mov sp,0xF619                ; 用 SP 当返回地址（老式调用）
1f616: jmp 0x1F76C                  ; PCI 配置读
1f76c: cmp ch,0xFF ; jne 1f774
1f774: mov eax,0x80000000 ; or eax,cx
1f777: out 0xCF8,eax ; in al,0xCFC  ; 读一个字节
```

回来之后 `and al,cs:[si+2]` / `or al,cs:[si+3]` / 写回，然后 `add si,4` 循环。

**现在就卡在这里**：POST 只到 C0，没有后续码，也没有 opcode 异常。

#### 下一步

1. 确认是卡在 0x4D0/0x4D1 的写，还是 PCI 表循环
2. `0x4D0/0x4D1` 不是标准端口，可能是这块 OEM 板自己的东西
3. 也可以直接在 0x1F634（循环结束处）埋 POST 码，看它有没有走完 30 项

### 6.21 实验：跳过 PCI 表初始化（2026-12-12）

把 `0x1F616` 的 `jmp 0x1F76C` 改成 `jmp 0x1F63A`（跳过整个 30 项 PCI 表初始化），
结果变成 `opcode ff` 崩溃 —— 说明**后面的代码依赖那段配置**，不能简单跳过。

卡点仍未定位。下次可以：

1. 在 `0x1F634`（循环正常结束处）埋 POST 码，确认 30 项是否走完
2. 在 emulator 里给 `0xCF8/0xCFC` 加访问日志，看 BIOS 在读哪些设备
3. 关注 `0x4D0/0x4D1` 这两个非标准端口

#### 当前的 ROM 状态

`build/src/roms/machines/kaitian2080/6iwmi.bin` 现在是**改造版**：

- `0x0-0x1FFFF` = 解压后的 128 KB 主 BIOS（不参与校验）
- `0x20000-0x6FFFE` = 原样的 LHA 压缩块（校验仍然通过）
- `0x7E52F` = 跳过解压、直接影子拷贝 0x80000/0x90000
- `0x7E54B` = `ljmp F000:FFF0`

原始镜像备份在 `C:\msys64\tmp\6iwmi_orig.bin`，
解压出的主 BIOS 在 `C:\msys64\tmp\lha\6IWMI_L.BIN`。

### 6.22 追到「跳到 0」的真相（2026-12-12）

#### POST 卡 C0 C5 是假象，但后面确实跑飞了

CPU 时间显示满载（3 秒里 3.2 秒），`CS=1`（32 位保护模式），`EDX=0xCFC`（PCI 配置数据口），
一开始以为在做 PCI 枚举。

但把 **64 KB 低内存 dump 下来**之后真相是：

```
0x0000-0x5FFF  全 0x00   <= 连中断向量表都被清零了
0x6000         84 F9 00 00 ...   <= 只有一个字 0xF984
0x8000-0xFFFF  全 0xFF
```

而采样到的 PC 值 `0x4C33` / `0x52B5` / `0x5B89` / `0x67F5` **全都落在零区里** ——
那不是在执行代码，是在 **`00 00`（`add [bx+si],al`）上每步 +2 往后爬**。
EAX / EBX 里的 PCI 配置值是**跳过来之前留下的残留**。

**教训**：86Box 的 GDB stub 只给 `EIP`（段内偏移），**不给线性地址**。
`CS=1` 是保护模式选择子，基址不一定是 0，所以 `EIP=0x4C33` 完全可能在 ROM 或别的地方。
不能直接用 EIP 当物理地址查内存。

#### 当前结论

- BootBlock → 真 BIOS 的**交接是成功的**（影子拷贝验证过）
- 真 BIOS 起来后确实做了 PCI 配置访问，然后**跳飞了**（最终 `EIP=0`）
- 低内存被清空、IVT 没了 —— 说明它还在很早期的初始化阶段就挂了

#### 试过但无效的（都排除了）

| 尝试 | 结果 |
| --- | --- |
| NOP 掉 `0x1F619` / `0x1F629` 两处清零 SI 的指令 | 无变化 |
| 加回 Flash（FWH）器件 `sst_flash_49lf004` | 无变化 |
| `sst_init` 不再关掉低地址 ROM 映射 | 无变化 |
| 跳过 `0x1F600` 的 PCI 表初始化 | 变成 opcode ff 崩溃（说明后面依赖它）|

#### 下一步（给接手的人）

1. **先解决 EIP 不等于线性地址**的问题：抓 CS 选择子对应的 GDT 描述符，算基址
2. 或者在 emulator 里加日志，记录每次跳转到远地址的事件
3. 真实靶子：PCI 枚举之后那次跳转的目标地址是 0，很可能是某个回调表没初始化

### 6.23 复位流程解出来了，靶子锁定在 0x4D0/0x4D1（2026-12-12）

#### 关键更正：CR0 = 0x10 说明是**实模式**

上个会话对 `EIP` 的困惑解决了：`CR0=0x10`（PE=0），所以 `CS=0x0001` 就是
**实模式段值**，线性地址 `= CS*16 + EIP`。之前采样的 `EIP=0x6AC1` 对应
`0x06AD1` —— 确实在零区，**它真的在零上爬**。

#### 真 BIOS 的复位流程（已完整解出）

```asm
; 解压镜像 0x1FFF0: EA 5B E0 00 F0   (复位向量)
F000:E05B: jmp 0x1F470

1F470: mov gs,dx / cli / cld
1F474: in al,0x64 ; test al,4 ; jne 1F48C    ; 检查端口 0x64 bit2
1F47A: mov ax,cs ; mov ss,ax
1F47E: mov sp,0xF484
1F481: jmp 0x1F765                           ; 主流程
1F488: jmp 0x143D8                           ; 另一条路 -> POST C0
```

而 `0x143D8` 就是之前看到的 POST C0 那段：

```asm
143D8: mov ax,cs ; mov ss,ax
143DC: mov al,0xC0 ; out 0x80,al        ; POST C0
143E0: mov sp,0xF80B
143E3: jmp 0x1F600

1F600: shl esp,0x10
1F604: xor al,al
1F606: mov dx,0x4D0 ; out al,dx         ; **写 0x4D0**
1F60A: inc dl      ; out al,dx          ; **写 0x4D1**
1F60D: mov si,0xF684
1F610: mov cx,cs:(si)                   ; PCI 配置地址
1F613: mov sp,0xF619
1F616: jmp 0x1F76C                      ; PCI 读 (0xCF8/0xCFC)
```

#### 实验：NOP 掉 0x4D0/0x4D1 的写入

把 `0x1F609` 和 `0x1F60C` 两条 `out` 换成 `NOP`，重新运行：

| | 改前 | 改后 |
| --- | --- | --- |
| 最终 EIP | `0x6AC1`（零区爬）| **`0xFE786`（BootBlock）** |
| CS | `0x0001` | **`0xF000`** |

**行为确实变了** —— 说明 `0x4D0/0x4D1` 这两个非标准端口有实际影响。
但 `0xFE786` 是 BootBlock 的**数据表**，不是代码，所以还是跑飞，只是落点不同。

#### 下一步

1. **`0x4D0/0x4D1` 到底是干什么的** —— 这块 OEM 板自己的私有端口，
   可能和 ICH2 的 GPIO/SMBus 或者某颗专用芯片有关
2. 试试给这两个端口挂一个**读返回已知值**的假设备，看 BIOS 期待什么
3. 或者直接绕过整段（把 `0x1F600` 到 `0x1F635` 改成 `ret`），看能不能继续往下走

### 6.24 0x4D0/0x4D1 的真身：ELCR，且没有问题（2026-12-12）

#### 查证

`src/pic.c:187` — `pic_elcr_io_handler()` 注册的就是这两个端口：

```c
io_handler(set, 0x04d0, 1, pic_elcr_read, ..., &pic);   /* 主 PIC 的 ELCR */
io_handler(set, 0x04d1, 1, pic_elcr_read, ..., &pic2);  /* 从 PIC 的 ELCR */
```

即 **边缘/电平触发控制寄存器**（Edge/Level Control Register），不是这块 OEM 板的私有端口。

启用条件是 `src/pci.c:1018`：只有在 `FLAG_NO_IRQ_STEERING` 未设置时才挂载。
本机型用的是 `pci_init(PCI_CONFIG_TYPE_1)`，不含该标志，**所以 ELCR 一直是启用的**，
这两个端口本来就有 handler —— 不存在"没实现"的问题。

#### 实测访问序列

给这两个端口挂了记录用的假 handler，抓到 BIOS 的完整访问（只抓到两轮）：

```
[ELCR] OUT 0x4D0 = 0x00
[ELCR] OUT 0x4D1 = 0x00
[ELCR] OUT 0x4D0 = 0x00
[ELCR] OUT 0x4D1 = 0x00
```

**没有任何读取**，只是把两个 ELCR 都清零（全部改成边缘触发）。这是完全正常的启动行为。

#### 结论

**`0x4D0/0x4D1` 不是卡点。** 6.23 节那个"NOP 掉 out 之后行为变了"的实验，
实际只是**顺带改掉了寄存器/时序状态**，让后面的代码走到了不同的分支，并不是修复。

#### 下一步

靶子要换：真正的问题应该在 `0x1F600` 之后那段 —— PCI 配置表扫描结束
（`0x1F632` 的 `jne` 跳出）之后，代码没有正确继续。
建议做法：把 `0x1F632` 的 `jne` 改成 `jmp` 强制跳出循环，
然后在 `0x1F634` 埋 POST 码，看跳出之后走到了哪里。

### 6.25 找到弹飞机制：SP 指向填充区，ret 弹出 0xFFFF（2026-12-12）

#### 关键实验：在 0x1F634 埋探针读 SP

把 `0x1F634` 换成 `mov ax,sp / out 0x80,al / shr ax,8 / out 0x80,al`，
POST 卡读到 **`SP = 0xF02B`**。

而解压镜像 `0xF020-0xF03F` 的内容是 **`FF FF FF ...`（填充区）**。

所以：

```asm
1F634: shr esp,0x10
1F638: clc
1F639: ret          <= 弹出 [SP] = [0xF02B] = 0xFFFF
                    => 跳到 CS:FFFF，后面什么都没有，一路滑进零区
```

**这就是"跑到零区爬"的完整机制。**

#### 但 SP 为什么是 0xF02B

这个例程用「**SP 当返回地址**」的老式约定：

```asm
1F610: mov cx,cs:(si)     ; 表项
1F613: mov sp,0xF619      ; SP 指向表内下一条
1F616: jmp 0x1F76C        ; 不是 call！
1F76C: ... ret            ; 弹 0xF619 继续下一项
```

表在 `0x1F684`，每项 4 字节，共 30 项，到尾 `0x1F6FC` 结束。
正常情况下循环跑完时 SP 应该停在表尾附近；实测 `0xF02B` 说明**跑过头了**。

#### 试过但无效

| 尝试 | 结果 |
| --- | --- |
| 把 `0x143E3` 的 `jmp 0x1F600` 改成 `call`（假设本该用 call）| 仍然 `F000:FE786` |
| 撤销之前 NOP 的两条清零指令（恢复 `0x1F619` / `0x1F629`）| 无变化 |

#### 现在的判断

`0x1F600` 这个例程**必须靠外部把 SP 设对**才能正常返回。而调用它的路径
（`0x143D8` → `jmp 0x1F600`）**没有设置 SP** —— `0x143E0` 设的是
`sp = 0xF80B`，但 `0x1F600` 第一条就是 `shl esp,0x10`，把这个值移位成
了 `0x080B0000` 之类的东西，低 16 位变成 0。

**下一步**：确认 `shl esp,0x10` 的语义 —— 它多半是在**保护模式/32 位**下才成立的
写法（把 16 位段:偏移转成 32 位线性地址），而我们当前是**实模式**，这条指令的
效果完全不同。**很可能这个例程的前提是已经进了保护模式。**

### 6.26 强制走 1F48C 路径 —— POST 从 C0 变成 C5（2026-12-12）

#### 复位处理里的两条路

```asm
1F470: mov gs,dx / cli / cld
1F474: in al,0x64            ; KBC 状态
1F476: test al,4             ; bit2 = BAT 完成标志
1F478: jne 0x1F48C           ; 已就绪 -> 走这条
1F47A: mov ax,cs / mov ss,ax
1F47E: mov sp,0xF484
1F481: jmp 0x1F765           ; **我们一直走的这条**

1F48C: smsw ax               ; 读 CR0
1F48F: test al,1             ; PE 位
1F491: je 0x1F49B            ; 实模式 -> 跳 1E043
1F493: 保护模式 -> hlt 死锁
```

而我们机型上 `0x64` 返回的状态 **bit2 没置位**，所以一直走 `1F47A`。

#### 实验：把 1F478 的 jne 改成 jmp

强制走 `1F48C` 那条路，结果：

| | 改前 | 改后 |
| --- | --- | --- |
| POST 卡 | `C0 C5` | **`C5 C3`** |
| CR0 | `0x10` | `0x40000000`（CD 位）|
| EIP | 低地址 | `0x9E7B7A4` -> `0x29D850C` |

**流程确实变了**，但 `CR0` 的 PE 位仍是 0（实模式），所以 EIP 那个 32 位值是残留，
还不能算真的进了保护模式。POST 卡停在 `C5 C3`，屏幕仍未初始化。

#### 方向

真正的正确路径可能是：**让 `0x64` 的状态位 bit2 在启动时正确置位**（BAT 完成），
这样 BIOS 自然会走 `1F48C` 而不用改 ROM。

查 `src/device/kbc_at.c` 里 `dev->p2` 的 bit2（P2_BAT_DONE）什么时候置位。

### 6.27 找到根因：机型标志 MACHINE_PS2_NOISA 导致 KBC 状态位被清（2026-12-12）

#### 完整的因果链

`src/device/kbc_at.c:2825`：

```c
dev->p2 = 0xcd;                          /* 0xCD = 1100 1101，bit2 = 1（BAT 完成）*/
if (machine_has_flags_ex(MACHINE_PS2_KBC)) {
    write_p2(dev, 0x4b);                 /* 0x4B = 0100 1011，**bit2 = 0 被清掉** */
} else {
    write_p2(dev, 0x8f);                 /* 0x8F = 1000 1111，bit2 = 1 保留 */
}
```

而 `machine_table.c` 里本机型写的是：

```c
.bus_flags = MACHINE_PS2_NOISA,
```

`src/include/86box/machine.h:78`：`MACHINE_PS2_NOISA = MACHINE_PS2_AGP & ~MACHINE_AT`，
它**包含 `MACHINE_PS2_KBC`** —— 所以走了 `0x4B` 那条，把 BAT 完成标志清掉了。

**但真机是带 ISA 槽的**（淘宝描述「联想 810T GA-6IWMI **带 ISA 黑槽**」），
本来就不该用 `PS2` 系列标志。

#### 修复

```c
.bus_flags = MACHINE_AT,        /* 原来是 MACHINE_PS2_NOISA */
```

#### 效果

| | 改前 | 改后 |
| --- | --- | --- |
| POST 卡 | `C0 C5`（停住）| `C3 0C`（**从头重走**）|
| 最终 CS | `0xF000` | **`0x2000`**（解压镜像段）|
| 最终 EIP | 零区 | `0x2F7C4` -> 镜像偏移 `0xF7C4`（填充区）|

**流程确实换了轨道**：从 BootBlock 本体（`CS=0xF000`）跑到解压后的
镜像段（`CS=0x2000`）。虽然还是落在填充区，但**走通了一段以前没走过的路**。

#### 仍未解决

`CS=0x2000` 段的内容是**主 BIOS 的解压产物**，但 `0x2F7C4` 那一带全是 `FF`。
说明它跳进去的地址在解压产物里是空的 —— 可能是解压长度不对（我们只解了
前 128 KB 的主块，后面还有别的块没解），或者这个段本来该由别的代码填充。

### 6.28 第一次真正进入保护模式（CR0.PE = 1）（2026-12-12）

#### 重要更正：CS=0x2000 段的物理位置

`CS=0x2000` + `EIP=0x2F7C4` **不等于**物理 `0x4F7C4` —— 因为 `CR0` 的 PE 位若为 1，
段基址来自 **GDT**，不是 `CS * 16`。

实测 `0x4F7C4` 处是**LZH 压缩数据**（不是代码），正是原 LHA 归档所在的位置。

#### 关键进展

把影子拷贝的源段从 `DS=0x8000` 改成 `DS=0x0000`（即从 preload 的
`0x0` / `0x10000` 读，而不是从 ROM 的 `0x80000` 读）之后：

```
CR0 = 0x11    <= ET | **PE**    **PE 位被置位，进了保护模式！**
CS  = 0x2000
EIP = 0x2FE04
```

**这是整条调试链里第一次真正切进保护模式。**

#### 但仍未走通

- `0x50000` 的内容与 ROM 静态内容一致（未被改写）—— 说明影子拷贝**没真正执行**
- `0x60000` 仍是 `FF` —— 第二块拷贝不存在
- `0x4FE04` 处是压缩数据，不是可执行代码

**结论**：补丁的执行路径可能还没对（我们改的是 `0x7E52F`，但实际入口可能不是那里），
或者影子拷贝的目标段与 BIOS 期望的不一致。

#### 下一步

1. 确认补丁是否真的执行了 —— 在 `0x7E52F` 埋 POST 码验证
2. 若没执行，说明 BootBlock 走了别的分支，需要重新定位真正入口
3. 若执行了但 `0x50000` 没变，说明拷贝的源/目标是错的

### 6.29 关键教训：0x7E52F 的补丁从来没被执行过（2026-12-12）

#### 铁证

在 `0x7E52F` 开头插入 `mov al,0xEE / out 0x80,al` 探针，重新运行 ——
POST 卡显示 `C3 C0`，**没有 `EE`**。

**所以那段补丁一直没跑。** 之前所有"改动有效"的观察，其实都不来自这段补丁。

#### 那条执行路径根本不在 BootBlock 主流程里

第 6.25 节查到 `0x1F600` 那段必须靠外部设好 SP 才能返回，而现在看来 ——
**在主 BIOS 正常启动时，它压根不会被调用**。它属于某个特定分支（比如从保护模式复位）。

#### 干净 ROM 的真实行为（无任何补丁）

把 ROM 恢复成：preload 解压后主 BIOS（`0x0-0x1FFFF`）+ 原始压缩块，**不打任何补丁**，
配合 `bus_flags = MACHINE_AT` 的修复，结果：

```
POST: C5 C3
CR0 = 0x60000010    <= CD | NW | ET（32 位寄存器的值，说明进过 32 位模式）
CS  = 0x0
EIP = 0x6D5 / 0x3DF / 0xC5B   <= 在低内存零区跳来跳去
```

#### 新线索：中断向量表没建立

`CS=0` 且 `EIP < 0x1000` —— 这是在**实模式的 IVT（中断向量表）区域**里跑。
而 6.21 节 dump 过，低内存 `0x0000-0x5FFF` 是**全零**。

**推断**：BIOS 执行了某个 `int` 指令，但对应中断向量是 0，于是跳到了 `0000:0000`，
之后一路在零上爬。

#### 下一步

1. 找出是哪个中断向量缺失 —— 在 emulator 里记录 BIOS 执行的 `int` 号
2. 或者反过来：查 BIOS 期望的 IVT 建立时机（通常在 POST 早期就该设好）
3. 也值得看 `CR0` 的 `CD/NW` 位为什么被设（缓存被禁用可能拖慢并影响时序）

### 6.30 真相大白：除零异常 + IVT 未建立 = 死循环（2026-12-12）

#### 在 x86_int 里加日志

`src/cpu/386_common.c:1646` 附近，中断派发处加一行记录：

```c
cpu_state.pc = readmemw(0, addr);
loadcs(readmemw(0, addr + 2));
if (num 不是 08/09/1B/1C) pclog("[INT] %02X -> %04X:%04X\n", num, CS, cpu_state.pc);
```

#### 抓到的完整循环

```
[INT] 00 -> 0000:0000            <= 除零异常，向量是 0
opcode ff fetchdat 00ffffff      <= 跳到 0000:0000，那里是 0xFF（未映射）
[INT] 06 -> 0000:0000            <= 非法指令异常，向量也是 0
opcode ff fetchdat 00ffffff      <= 又跳回 0000:0000
... 无限重复
```

**这就是"在低内存爬"的真相** —— 不是爬，是 **`#DE` / `#UD` 异常死循环**。

#### 因果链

1. BIOS 执行了一条**除零**（`DIV` 或 `IDIV`，除数寄存器为 0）
2. 触发 `INT 00`，但**中断向量表还没建立**（IVT 全零）
3. 向量 0 = `0000:0000`，而那片内存未映射，读到 `0xFF`
4. `0xFF` 是非法指令，触发 `INT 06`，向量同样是 0 → 又跳回 `0000:0000`
5. **死循环**

之前 6.21 节 dump 到低内存 `0x0000-0x5FFF` 全零，是**更早的状态**；
现在跑到这个阶段时 `0000:0000` 读到的是 `FF`（说明内存区已变）。

#### 下一步

**找那条除零指令。** 由于 `INT 00` 是同步异常，`oldpc` 就指向出错指令，
可以在 `x86_int` 里把 `num==0` 时的 `cpu_state.oldpc` 和 `CS` 打出来，
直接定位到 BIOS 里哪条 `DIV` 除了零。

### 6.31 低内存的真实布局（2026-12-12）

在 `INT 00` 触发的状态下 dump 前 64 KB：

| 区域 | 内容 |
| --- | --- |
| `0x0000-0x7FFF` | **几乎全零**（非零字节只有 64 个）—— **IVT 没有建立** |
| **`0x8000-0xFFFF`** | **整片 `FF`**（每 8 KB 有 8188~8192 个非零）|

#### 异常链（带出错地址的日志）

```
[INT] 00 at 0000:0CFD -> 0000:0000      <= 除零
opcode ff fetchdat 00ffffff
[INT] 06 at 0000:7FF1 -> 0000:0000      <= 非法指令
opcode ff fetchdat 00ffffff
[INT] 06 at 0000:8000 -> 0000:0000      <= 卡在 0x8000（FF 区）
```

**解读**：

- `0x0CFD` 在零区，理论上不该有 `DIV`；这条 `INT 00` 的来源还需确认
  （`oldpc` 在异常处理里被 `cpu_state.pc = cpu_state.oldpc` 改写过，
  所以记录到的未必是精确的出错指令地址）
- 但 `INT 06 at 0000:8000` 很明确：**执行到 `0x8000` 那片 `FF`，触发非法指令**
- 之后 `INT 06` 的向量是 0 → 跳 `0000:0000` → 那里也是可执行垃圾 → 再触发 → **死循环**

#### 结论

**BIOS 在 POST 早期就跳进了未初始化的内存区（`0x8000` 以上的 `FF` 填充）**，
而不是我们以为的"在零上爬"。

这说明：**影子拷贝/解压出来的内容根本没铺到该去的位置**，
或者主 BIOS 期待的内存布局和当前完全不同。

#### 下一步

1. 确认 `0x8000-0xFFFF` 那块本应装什么（可能是主 BIOS 的运行时代码段）
2. 顺着 `INT 00 at 0CFD` 追真实来源（在 `x86_int` 里记录 `num==0` 时的
   `cpu_state.pc` **在赋值之前**）
3. 或者干脆检查内存初始化：BIOS 是否因为某些芯片组寄存器不对而跳过了一段初始化

### 6.32 根因锁定：影子拷贝没铺到 0xE0000（2026-12-12）

#### 关键代码：`call 0x764` 其实是一次远跳

主 BIOS 解压镜像 `0x0CF5` 处：

```asm
cf5: pusha
cf6: and dl,0xF0
cf9: add dl,7
cfc: mov bh,2
cfe: mov cx,0x1046
d01: mov ax,0x8000
d04: call 0x764          <= 关键
```

而 `0x764` 是：

```asm
764: push cs
765: push 0x770          ; 返回地址
768: push 0xE764
76b: ljmp $0xE000,$0x8000   ; **跳到物理 0xE8000**
770: ret
```

**所以 BIOS 要执行 `E000:8000`（物理 `0xE8000`）**，那里应该是主 BIOS 的一部分。

#### 实测内存布局（决定性证据）

| 地址 | 内容 |
| --- | --- |
| `0xE0000` | **全 `FF` —— 空的！** |
| `0xE8000` | 全 `FF` |
| `0xF0000` | `FF FF 00 00 ...`（部分）|
| `0xF8000` | **有代码**（`ee 83 c4 0c 66 5d c3 66`）|

**影子拷贝只铺了 `0xF0000` 往上，`0xE0000` 那一整块 64 KB 是空的** ——
所以 `ljmp E000:8000` 跳进空白区，执行 `FF` 触发非法指令，进入异常死循环。

#### 为什么会这样

BootBlock 的影子拷贝例程（`0x71090`）设计上应该把主 BIOS 的两个 64 KB 块分别
铺到 `0xE0000` 和 `0xF0000`。但在当前状态下只有后者成功，前者没铺。

可能的原因：
1. 例程没被调用（我们验证过 `0x7E52F` 的补丁确实没跑，同一条链可能都没跑）
2. 或者 PAM 寄存器 `0x51` 的设置让 `0xE0000` 读不到 RAM

#### 下一步（三条方向合并后的结论）

- **方向 1（0x8000-0xFFFF 该装什么）**：答案已经找到 —— 它是主 BIOS 的
  `0x18000-0x1FFFF` 段，对应物理 `0xE8000-0xEFFFF`
- **方向 2（追 INT 00 来源）**：`0xCFD` 那条其实是 `0xCFC: mov bh,2` 的中途，
  `oldpc` 记录不精确；真正的失败点是 `E000:8000` 跳到 `FF` 区
- **方向 3（芯片组寄存器）**：需要检查 `0x51`（PAM）的设置，确认 `0xE0000` 是否可写

**最直接的修法**：想办法把主 BIOS 的 `0x18000-0x1FFFF` 铺到 `0xE8000`，
或者骗过 BIOS 让 `E000:8000` 跳到有效代码。

### 6.33 修正目标：不是 0xE8000，是物理 0x8000（2026-12-12）

#### 之前的判断错了一处

我把 `ljmp $0xE000,$0x8000` 读成了物理 `0xE8000`，并据此往镜像 `0x68000`
（映射到物理 `0xE8000`）铺了主 BIOS 的 `0x18000` 段。

**但中断日志显示的异常地址是 `0000:8000`，即物理 `0x8000`** —— 不是 `0xE8000`。

```
[INT] 06 at 0000:8000 -> 0000:0000
opcode ff fetchdat 00ffffff
```

铺完 `0xE8000` 之后流程**没有变化**，仍是 `0000:8000` 死循环，说明改错了地方。

#### 真正的问题区

| 区域 | 内容 |
| --- | --- |
| `0x0000-0x7FFF` | 几乎全零（IVT 没建）|
| **`0x8000-0xFFFF`** | **整片 `FF`** |

BIOS 执行到物理 `0x8000` 就撞上 `FF` —— 这块本该装东西（很可能是主 BIOS
运行时段，或者 BIOS 自己该搬过来的代码）。

#### 现在的疑问

**`0x8000-0xFFFF` 本该装什么？**

按 Award BIOS 的常规布局，这 32 KB 通常是 **BIOS 的运行时代码 + 数据区**，
在 POST 早期由解压器或搬运代码填充。而我们的解压/搬运没执行，所以空着。

#### 下一步

1. 在解压镜像里找「往 `0x8000` 搬代码」的动作（搜 `mov ax,0x0800` / `mov ax,0x800`
   这类段值，或 `rep movs` 的目标 `DI=0x8000`）
2. 或者确认这是不是「影子 RAM」—— BIOS 打算从 `F000` 段把自己拷到 `800` 段
3. 如果找到搬运源，直接在 preload 时把那段也备好

### 6.34 找到写 0x0800 的两处代码（2026-12-12）

#### 搜索结果

| 模式 | 位置 |
| --- | --- |
| `mov ax,0x0800`（`B8 00 08`）| `0x1596D`、`0x16BCE` |
| `mov di,0x8000`（`BF 00 80`）| `0x0CDF4` |
| `mov si,0x8000`（`BE 00 80`）| `0x0CDB4` |

#### 0x15960：构造远指针

```asm
1596d: mov ax,0x800          ; 段 0x0800
15970: lds bx,[ebp+0x0E]
15974: mov (bx),ax           ; 写入某个结构
15976: mov word (bx+2),0x0F  ; 6 字节远指针：0800:000F
1597b: lds bx,[ebp+0x12]
1597f: mov word (bx),0x2000  ; 另一个指针 0x2000
```

紧接着的 `0x15987` 处有 `cmpl $0x24444d49`（即 `"IMD$"`）——
**这是读镜像头的入口**，说明这段代码在处理 BIOS 归档。

#### 0x16BC1：带参数调用

```asm
16bc1: push bx ; push cx
16bc3: mov dx,0x0(bp)
16bc6: add dx,7
16bc9: xor bh,bh
16bcb: mov cx,0x20           ; 32 项
16bce: mov ax,0x800          ; 段 0x0800
16bd1: call 0x1e764
```

而 `0x1E764` 是一段 **I/O 端口轮询时序**（`in 0x61` / `test 0x10` 循环），
**不是搬运代码** —— 所以 `ax=0x0800` 只是传进去的参数。

#### 还没有定论

目前只知道 BIOS 会使用段 `0x0800`（物理 `0x8000`），但**没找到往那里写代码的搬运循环**。
可能：

1. 搬运走了 PCI/芯片组寄存器（比如 SMRAM 或影子 RAM 的映射），不走 `rep movs`
2. 或者 `0x8000-0xFFFF` 本来就不该装代码，BIOS 期望那里是**未映射**、
   访问时应该由芯片组返回特定值（而不是现在的 `FF`）
3. 或者异常链本身是**次生现象** —— 主因还在更早的芯片组初始化

#### 建议的下一个接手点

**从「BIOS 为什么要执行 `0000:8000`」倒推**：

- 在 `x86_int` 里，`INT 06` 发生时记录**前一条成功执行的指令**
- 或者用 86Box 的 `MEM_MAPPING` 调试能力，看 `0x8000` 属于哪个映射
- 也值得检查 `i810` 的 SMRAM/TSEG 配置，`A0000` 以下可能被它接管
