# OBS Alpha Packer

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)

将透明视频的 Alpha 通道打包到画面下半部分，实现用标准编码器 (H.264/HEVC/AV1) 录制透明视频。

**作者**: 葵花fa
**支持平台**: Windows / macOS

## 功能特性

- ✅ 使用标准编码器录制透明视频（无需 ProRes/MOV）
- ✅ 支持硬件加速编码（NVENC/QSV/AMF/VideoToolbox）
- ✅ 自动检测分辨率限制并智能处理
- ✅ 内置 Dock 控制面板，操作便捷
- ✅ 中英文双语支持
- ✅ Windows 安装程序，一键安装/卸载

---

## 下载安装

### Windows（推荐使用安装程序）

从 [Releases](https://github.com/sunflowerfa/alphaPacker/releases) 下载：

| 文件 | 说明 |
|------|------|
| `OBS-Alpha-Packer-Setup-x.x.x.exe` | **安装程序（推荐）** |
| `obs-alpha-packer-windows-x64.zip` | 便携版 ZIP |

**安装程序特性**：
- 自动检测 OBS 安装目录
- 支持中英文界面
- 自动创建卸载程序

**卸载方法**：
- Windows 设置 → 应用 → 已安装的应用 → 搜索 "OBS Alpha Packer" → 卸载

### macOS

从 [Releases](https://github.com/sunflowerfa/alphaPacker/releases) 下载 `obs-alpha-packer-macos.zip`，解压后将 `.plugin` 文件复制到：

```
~/Library/Application Support/obs-studio/plugins/
```

---

## 原理

```
原始画面 (1920x1080)          打包后 (1920x2160)
┌─────────────────┐          ┌─────────────────┐
│                 │          │   RGB 色彩      │
│   RGBA 画面     │    →     │   (上半部分)    │
│                 │          ├─────────────────┤
└─────────────────┘          │   Alpha 灰度    │
                             │   (下半部分)    │
                             └─────────────────┘
```

Alpha 通道以灰度图形式存储在下半部分（白色=不透明，黑色=透明），后期可通过轨道遮罩恢复透明度。

---

## 快速开始

### 1. 打开 Dock 面板

菜单栏 → **视图** → **Alpha Packer**

### 2. 配置录制

| 设置 | 说明 |
|------|------|
| **目标源** | 选择要录制的透明源（如 Spout、浏览器源等） |
| **输出目录** | 文件保存位置 |
| **编码器** | 推荐 NVENC HEVC 或 x264 |
| **码率控制** | 推荐 CQP |
| **CQP 值** | 15-20（越小质量越高） |

### 3. 开始录制

点击 **开始录制** → 完成后点击 **停止录制**

---

## 分辨率支持

### 自动处理机制

插件会自动检测并处理分辨率限制：

| 源分辨率 | 打包后 | 处理方式 |
|----------|--------|----------|
| 1080p (1920×1080) | 1920×2160 | ✅ 直接录制 |
| 4K (3840×2160) | 3840×4320 | ✅ 直接录制 |
| 8K (7680×4320) | 7680×8640 | ⚠️ 自动缩放 |

### 8K 源处理

当 8K 源打包后高度超过 NVENC 限制 (8192)：

1. **自动回退**：x264 → NVENC HEVC/AV1
2. **自动缩放**：等比例缩放至 8192 以内（约 5% 分辨率损失）
3. **画面完整**：无裁切，保留完整内容

```
8K 源处理流程：
7680×4320 → 打包 → 7680×8640 → 自动缩放 → 7280×8192 → NVENC HEVC 录制
```

---

## 推荐设置

| 用途 | 编码器 | 码率控制 | 参数 | 说明 |
|------|--------|----------|------|------|
| **高质量** | NVENC HEVC | CQP | 15-18 | 推荐，硬件加速 |
| **兼容性** | x264 | CQP | 18-22 | 软件编码，CPU 占用高 |
| **小文件** | NVENC H.264 | CBR | 10-20 Mbps | 文件体积小 |

---

## 后期处理

在剪辑软件中恢复透明通道：

> **核心原理**：创建原始尺寸的序列（如 1920×1080），通过调整两层素材的 Y 位置，分别显示上半部分（RGB）和下半部分（Alpha），再用轨道遮罩合成。

### Premiere Pro（1920×1080 序列）

1. **创建序列**：分辨率 1920×1080（原始尺寸，不是 2160）
2. **放置素材**：将 Alpha Pack 视频拖入时间线，Alt+拖动复制一份
   ```
   V2: alpha_pack_video.mp4  ← 内容层
   V1: alpha_pack_video.mp4  ← 遮罩层
   ```
3. **调整 V2 位置**：效果控件 → 运动 → 位置 Y = **1080**（序列高度）
4. **调整 V1 位置**：效果控件 → 运动 → 位置 Y = **0**
5. **应用轨道遮罩**：V2 添加「轨道遮罩键」→ 遮罩: V1，合成使用: 遮罩亮度

### After Effects（1920×1080 合成）

1. **创建合成**：分辨率 1920×1080
2. **添加素材两次**：
   ```
   图层1: alpha_pack_video  ← 内容层
   图层2: alpha_pack_video  ← 遮罩层
   ```
3. **图层1 位置**：`960, 1080`（Y = 合成高度）
4. **图层2 位置**：`960, 0`
5. **图层1 轨道遮罩**：选择「亮度遮罩 "图层2"」

### DaVinci Resolve（1920×1080 时间线）

1. **创建时间线**：分辨率 1920×1080
2. **放置素材两份**
3. **轨道2 位置 Y**：**-540**（向上偏移半个序列高度）
4. **轨道1 位置 Y**：**+540**（向下偏移）
5. **轨道2 合成**：勾选「使用轨道遮罩」

### 位置公式速查

| 软件 | 内容层 (RGB) | 遮罩层 (Alpha) |
|------|--------------|----------------|
| Premiere Pro | Y = 序列高度 | Y = 0 |
| After Effects | Y = 合成高度 | Y = 0 |
| DaVinci Resolve | Y = -高度/2 | Y = +高度/2 |

---

## 滤镜模式（可选）

除了 Dock 面板，还可以使用滤镜模式配合其他录制插件：

1. 添加 **源克隆** → 选择透明源
2. 右键源克隆 → 滤镜 → 添加 **Alpha 通道打包器**
3. 使用 **Source Record** 等插件录制

---

## 构建

### 依赖

- CMake 3.16+
- OBS Studio (已安装)
- Qt6 (可选，用于 Dock 面板)
- **Windows**: Visual Studio 2019/2022
- **macOS**: Xcode Command Line Tools

### 构建命令

**Windows**:
```powershell
.\build.ps1             # 仅构建
.\build.ps1 -Install    # 构建并安装
```

**macOS**:
```bash
./build.sh              # 仅构建
./build.sh install      # 构建并安装
```

### 构建安装程序 (Windows)

```powershell
cd installer
.\build-installer.ps1
```

需要安装 [Inno Setup 6](https://jrsoftware.org/isdl.php)。

---

## 安装路径

### Windows（安装程序）

```
<OBS安装目录>\
├── obs-plugins\64bit\
│   └── obs-alpha-packer.dll
└── data\obs-plugins\obs-alpha-packer\
    ├── alpha-packer.effect
    └── locale\
        ├── en-US.ini
        └── zh-CN.ini
```

### macOS

```
~/Library/Application Support/obs-studio/plugins/
└── obs-alpha-packer.plugin/
```

---

## 常见问题

**Q: 预览黑屏？**
A: 检查是否选择了目标源，且目标源有内容输出。

**Q: 录制文件在哪？**
A: 在设置的输出目录，文件名为 `alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: 8K 录制失败？**
A: 8K 源打包后超过编码器限制，插件会自动缩放（约 5% 分辨率损失）。如仍失败，请降低源分辨率。

**Q: 编码器报错？**
A: 插件会自动检测并回退到兼容的编码器。如果 x264 失败会尝试 NVENC HEVC。

**Q: 如何卸载？**
A: Windows 设置 → 应用 → 搜索 "OBS Alpha Packer" → 卸载

**Q: 支持哪些透明源？**
A: Spout、NDI、浏览器源、PNG 图像、带 Alpha 的视频、部分游戏捕获等。

---

## 致谢

- [OBS Studio](https://obsproject.com/)
- [Inno Setup](https://jrsoftware.org/isinfo.php)
