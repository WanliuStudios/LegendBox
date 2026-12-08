# WanliuStudios 图标重制与博客上线：完整进度记录

> 记录时间：2026-12-08
> 工作目录：`F:\Code\PCBox`（LegendBox 主仓库）
> 本次会话主题：**重做品牌图标（放弃 SVG 改用 PSD）+ 上线组织博客 + ROM 仓库公开**

---

## 一、这次做了什么（一句话版）

把之前那个"难看又抽象"的 SVG 图标整个推翻，用**看着画、边画边改**的方式重做了 `U Ɔ S` 图标，
产出分层 PSD + 多尺寸 PNG；同时上线了组织博客 <https://wanliustudios.github.io/>，
把 LegendBox-roms 仓库改为公开，并补上 ROM 版权声明。

---

## 二、图标重制（核心工作）

### 2.1 为什么推翻 SVG

上一版用纯 SVG 路径坐标生成，**问题出在流程上**：

| 问题 | 后果 |
| --- | --- |
| 生成时看不见渲染结果 | 全靠猜坐标 |
| 一次改一大片 | 错在哪不知道 |
| 路径语义搞混 | `sweep` 方向反了，弧跑到画面外 |

**新流程**：canvas 绘制 → **立即截图看** → 看图说问题 → 改参数 → 再看。

### 2.2 迭代过程（11 版）

| 版本 | 改了什么 | 结果 |
| --- | --- | --- |
| v1 | 初版，U 用 `arcTo` 画底 | ❌ U 底部像"带洞的方块" |
| v2 | U 改用半圆环 | ❌ S 压住蓝环，太挤 |
| v3 | 整体缩小重排 | ⚠️ 三个分开了，但 U 内腔没贯通 |
| v4 | 调 U 参数 | ❌ 整个画布被 U 填满 |
| v5 | 改 `arc` 方向 | ❌ U 变成一根竖条 |
| — | **单独调试 U**（放大 4 倍） | 🔍 定位到内弧方向错误 |
| v6 | 同心弧 | ✅ **U 形状终于对了** |
| v7 | U 加粗放大 | ⚠️ U 顶穿蓝环 |
| v8 | 整体右移 | ⚠️ 视觉平衡有改善 |
| v9 | **U 下移加粗 + S 改用字体** | ✅ 大突破 |
| v10 | U 再下移、S 放大右移 | ✅ 用户认可 |
| v11 | U 上提 6px | ✅ **定稿** |

### 2.3 关键技术坑（值得记下来）

#### 坑 1：canvas `arc` 的方向在 y 轴向下时是反的

```js
// 测试结果（在 512×512 画布上）
arc(cx, cy, r, Math.PI, 0, false)  // 红色：向上拱（∩）❌
arc(cx, cy, r, Math.PI, 0, true)   // 绿色：向下兜（∪）✅
```

**结论**：画 U 的外弧（左→底→右）用 `true`，内弧（右→底→左）用 `false`。

#### 坑 2：左右壁厚不等时，圆弧没法同心

想要"左笔粗、右笔细"，就得用两个不同圆心的弧，必然在底部留下**尖角或断层**。

**最终方案**：接受**等壁厚**（对称 U），底部完美闭合。视觉上完全够用。

#### 坑 3：手绘贝塞尔的 S 永远画不像

试了 6 次贝塞尔，全是"钩子"或"8 字形"。

**最终方案**：用 `fillText` + `Arial Black` 字体渲染。

```js
x.font = 'bold 168px "Arial Black", "Segoe UI", Arial, sans-serif';
x.textAlign = 'center';
x.textBaseline = 'middle';
x.fillText('S', 420, 262);
```

### 2.4 定稿参数（可直接复现）

```js
// canvas 512×512，透明底
const BLUE = '#1E6FD9', INK = '#16181d';

// Ɔ：蓝色圆环，开口朝左
const gcx = 196, gcy = 256, R = 112, sw = 33;
const gap = 42 * Math.PI / 180;
x.beginPath();
x.arc(gcx, gcy, R, Math.PI + gap/2, Math.PI - gap/2, false);
x.strokeStyle = BLUE; x.lineWidth = sw; x.lineCap = 'round'; x.stroke();

// U：与环同心，等壁厚
const uTop = 202, botY = 334;
const uOutR = 70, uWall = 34, uInR = uOutR - uWall;
const ucy = botY - uOutR;
const ucx = gcx;
// 外轮廓
x.moveTo(ucx - uOutR, uTop);
x.lineTo(ucx - uOutR, ucy);
x.arc(ucx, ucy, uOutR, Math.PI, 0, true);      // ← true：走底部
x.lineTo(ucx + uOutR, uTop);
// 顶部横杠 + 内轮廓
x.lineTo(ucx + uInR, uTop);
x.lineTo(ucx + uInR, ucy);
x.arc(ucx, ucy, uInR, 0, Math.PI, false);      // ← false：反向拱起
x.lineTo(ucx - uInR, uTop);
x.closePath();
x.fillStyle = INK; x.fill();

// S：字体渲染
x.font = 'bold 168px "Arial Black", "Segoe UI", Arial, sans-serif';
x.fillText('S', 420, 262);
```

### 2.5 产出文件

**目录**：`F:\Code\WanliuStudios-brand\icon-v2\`

| 文件 | 大小 | 说明 |
| --- | --- | --- |
| `WanliuStudios-icon.psd` | 1.1 MB | ⭐ **分层 PSD**，三图层：`S` / `U` / `C-shape` |
| `WanliuStudios.ico` | 28.9 KB | 多尺寸 ICO |
| `favicon.ico` | 29.8 KB | 同上（网页用） |
| `png/icon-16.png` ~ `icon-512.png` | 561 B ~ 16.1 KB | 8 个尺寸 |
| `c.png` / `u.png` / `s.png` | 9.8 / 13.4 / 17.2 KB | 三个图层单独导出 |
| `composite.png` | 25 KB | 白底合成图 |
| `icon-512-transparent.png` | 16.1 KB | 透明底主图 |
| `psd-preview.png` | 16.8 KB | 从 PSD 反向渲染（验证用） |
| `size-compare.png` | 19.7 KB | 多尺寸对比图 |

**PSD 结构验证**（用 `psd_tools` 读回）：

```
size: (512, 512) layers: 3
  layer 'S': (0, 0) (512, 512) visible=True
  layer 'U': (0, 0) (512, 512) visible=True
  layer 'C-shape': (0, 0) (512, 512) visible=True
```

---

## 三、组织博客上线

### 3.1 站点信息

- **地址**：<https://wanliustudios.github.io/>
- **仓库**：`WanliuStudios/wanliustudios.github.io`（public）
- **部署**：GitHub Pages，`main` 分支 + `/` 根目录，自动构建
- **技术**：纯静态 HTML/CSS，无构建步骤，带 `.nojekyll`

### 3.2 目录结构

```
F:\Code\WanliuStudios-blog\
├── index.html                          首页
├── 404.html                            自定义 404
├── favicon.ico                         多尺寸图标
├── .nojekyll                           跳过 Jekyll 处理
├── README.md                           仓库说明
├── assets\
│   ├── banner.png                      横版横幅（WANLI Ɔ STUDIOS）
│   ├── avatar.png                      头像
│   ├── logo.png                        新图标 512px
│   ├── favicon-32.png / favicon-128.png
└── posts\
    ├── from-pcbox-to-legendbox.html    ← 新增
    ├── legend-bios-imd.html
    └── first-legacy-machine.html
```

### 3.3 三篇文章

| 标题 | 日期 | 内容 |
| --- | --- | --- |
| **从 PCBox 到 LegendBox** | 2026-12-07 | 改名原因、LEGEND 历史、批量替换把 E 改成 M 的坑 |
| **LEGEND BIOS 的 IMD$ 封装** | 2026-12-06 | 字节级分析、分段地图、与零售 BIOS 对比 |
| **第一台跑起来的 LEGEND 机型** | 2026-12-06 | L-I845Q + i845 + P4 1.6GHz |

### 3.4 设计特点

- 亮色/暗色主题自动切换（`prefers-color-scheme`）
- 响应式，最大宽度 860px
- 系统字体栈（中英混排）
- 项目卡片 + 文章列表
- ROM 版权声明用蓝色左边框突出

---

## 四、仓库公开与版权声明

### 4.1 LegendBox-roms 改为 public

**原因**：不公开用户没法下载。

**验证**：

```
WanliuStudios/LegendBox-roms
  private = False
  size    = 66.8 MB
  default = master
```

**操作难点**：GitHub 的 `Change visibility` 有**四层弹窗**：

1. Change visibility → 2. Change to public → 3. I want to make this repository public
→ 4. I have read and understand these effects → 5. **Make this repository public**

**踩坑**：用浏览器脚本点到最后一步时，页面经常崩溃（`chrome-error://`）。
最终是**手动点完**的。

### 4.2 ROM 版权声明（已上线）

显示在首页 LegendBox-roms 卡片里：

> **关于 ROM 的版权**
>
> 本仓库中的文件均为各自权利人的财产，出于历史保存与兼容性研究的目的在此提供，
> 不代表授权分发。各文件版权归其原始权利人之所有。
>
> LegendBox 本体以 GPLv2 或更高版本发布，但**该许可证不涵盖 ROM 内容**。
> 请仅在你所在司法管辖区法律允许的范围内使用；如需商业使用或再分发，
> 请自行联系权利人取得授权。
>
> 如果你是权利持有人并希望移除某个文件，请在本仓库开一个 issue，我们会尽快处理。

**CSS 修复记录**：初版 `.disclaimer strong { display: block }` 把段落里的加粗
也变成了块级，句子被拆断。改成 `.disclaimer > strong` 只作用于直接子元素。

---

## 五、当前所有仓库状态

| 仓库 | 可见性 | 最新提交 | 说明 |
| --- | --- | --- | --- |
| `WanliuStudios/LegendBox` | public | `d8f052959` | 模拟器本体，分支 `pcbox` |
| `WanliuStudios/LegendBox-roms` | **public** | `master` | ROM 集合 66.8 MB |
| `WanliuStudios/.github` | public | — | 组织主页 README + banner |
| `WanliuStudios/wanliustudios.github.io` | public | `a37b8df` | 组织博客 |

### 提交历史（博客）

| 提交 | 内容 |
| --- | --- |
| `a37b8df` | 替换为 PSD 派生的新图标 + 完整 favicon |
| `2069fbb` | 加第三篇：《从 PCBox 到 LegendBox》 |
| `3070be1` | 修免责声明里的行内加粗 |
| `eed10e9` | 加 ROM 版权声明 |
| `df0a17a` | ROM 仓库公开后补下载说明 |
| `2d647f6` | 博客初版（首页 + 两篇文章） |

---

## 六、未完成/待办

### 🔴 需要手动操作

**上传新图标到组织头像**：

1. 打开 <https://github.com/organizations/WanliuStudios/settings/profile>
2. 点 **change avatar**
3. 选 `F:\Code\WanliuStudios-brand\icon-v2\png\icon-256.png`

**为什么不能自动化**：浏览器安全限制，JS 无法设置 `<input type="file">` 的值，
模拟拖拽也传不了真文件。

### 🟡 后续可选

- 把 `.github` 仓库的 banner 也换成新图标风格
- 博客加 RSS/Atom
- 图标做成 SVG 版本（这次 PSD 定稿后，可以用工具描出路径）

---

## 七、经验总结

### 这次做对了什么

1. **放弃"一次生成"，改成"边看边改"** —— 每版都截图确认
2. **出问题先隔离** —— U 画错时，单独放大 4 倍调试，而不是在完整图里猜
3. **用实验确定 API 行为** —— `arc` 方向不靠记忆，画四个测试用例跑一遍
4. **该换方案就换** —— 手绘 S 试了 6 次都不行，果断改用字体

### 教训

1. **批量替换是危险的** —— 之前改名时把 `QEvent` 改成了 `QMvent`，
   因为某些字符在脚本传输中丢失了
2. **GitHub 的三层弹窗不适合脚本操作** —— 该手动就手动
3. **验证要看到真实产物** —— PSD 生成后用 `psd_tools` 读回来渲染，而不是相信代码

---

## 八、附：环境与工具

| 项 | 值 |
| --- | --- |
| 主仓库 | `F:\Code\PCBox` |
| 博客仓库 | `F:\Code\WanliuStudios-blog` |
| 品牌素材 | `F:\Code\WanliuStudios-brand` |
| Python | `C:\Users\Administrator\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe` |
| 已装库 | `psd-tools 1.27.0`、`PIL`、`numpy` |
| SSH 密钥 | `~/.ssh/id_ed25519_legendbox`（走 443 端口） |

---

*本文档由 AI 助手整理，内容基于 2026-12-07 至 2026-12-08 的实际操作记录。*
