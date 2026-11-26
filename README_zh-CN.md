# Sunflowerfa - OBS Alpha Packer

**[🇺🇸 English](README.md)** | 🇨🇳 **中文** | **[🇯🇵 日本語](README_ja-JP.md)**

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-blue)](https://github.com/sunflowerfa/alphaPacker/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-orange)](LICENSE)

> 🎬 **用 H.264/HEVC 录制透明视频** — 文件小、GPU 加速、完美保留 Alpha 通道

将透明源的 RGBA 画面打包为「RGB + Alpha」结构，使用标准编码器录制。后期通过轨道遮罩还原透明通道。

| 对比 | ProRes 4444 | 绿幕方案 | Sunflowerfa Alpha Packer |
|------|-------------|----------|--------------------------|
| 1分钟 4K 文件 | ~15 GB | ~300 MB | **~200 MB** |
| 硬件加速 | ⚠️ 仅 macOS | ✅ | ✅ |
| Alpha 质量 | 完美 | 边缘损失 | **完美** |
| 半透明支持 | ✅ | ❌ | **✅** |

**作者**: 葵花fa | **平台**: Windows / macOS

## 功能特性

- ✅ 使用标准编码器录制透明视频（无需 ProRes/MOV）
- ✅ 支持硬件加速编码（NVENC/QSV/AMF/VideoToolbox）
- ✅ 自动检测分辨率限制并智能处理
- ✅ 内置 Dock 控制面板，操作便捷
- ✅ 中英日三语支持
- ✅ Windows / macOS 安装程序，一键安装/卸载

## 典型用例：虚拟主播录制

以下是虚拟主播（VTuber）使用本插件录制透明形象素材的典型工作流程：

### 工作流程图

```mermaid
flowchart LR
    A[" VTuber 软件<br/>(透明背景输出)<br/>───────────<br/>VTube Studio<br/>VSeeFace<br/>Live2D Cubism "] -->|" Spout/NDI<br/>透明推流 "| B[" OBS Studio<br/>(Spout2 捕获)<br/>───────────<br/>选择 Spout 源<br/>作为目标源 "]
    B -->|" Alpha Packer<br/>打包录制 "| C[" 透明视频文件<br/>(MP4)<br/>───────────<br/>后期软件还原<br/>透明通道 "]
```

### 步骤详解

#### 1. VTuber 软件设置

在您的 VTuber 软件中启用 **Spout 输出**（透明背景）：

| 软件 | 设置位置 |
|------|----------|
| **VTube Studio** | 设置 → 输出 → 启用 Spout2 |
| **VSeeFace** | 设置 → 启用 Spout 输出 |
| **Live2D Cubism** | 输出设置 → Spout |
| **VMagicMirror** | 设置 → Spout 输出 |

> **提示**：确保输出背景设置为透明，而非绿幕或纯色背景。

#### 2. 提升 Spout 输出分辨率（可选）

VTube Studio 默认 Spout 输出分辨率较低，可使用 [VTS_HDSpout](https://github.com/xiaoye97/VTS_HDSpout) 插件将输出分辨率提升至 4K：

1. 下载并安装 VTS_HDSpout 插件（[安装教程](https://www.bilibili.com/video/BV1Bg4y177Jg)）
2. 在 VTube Studio 中启用该插件
3. 设置 Spout 输出分辨率为 3840×2160

> **提示**：更高的 Spout 输出分辨率意味着更清晰的录制素材，推荐在硬件性能允许时使用 4K 输出。

#### 3. OBS 添加 Spout 源

1. 安装 [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin)
2. 在 OBS 中添加源 → **Spout2 捕获**
3. 选择 VTuber 软件的 Spout 输出

#### 4. Alpha Packer 录制

1. 打开 Dock 面板（OBS主窗口 → 停靠窗口 → Alpha Packer控制面板）
2. **目标源**：选择刚才添加的 Spout2 Capture 源
3. 配置编码器和码率
4. 点击 **开始录制**

#### 5. 后期处理

录制完成后，在剪辑软件中使用 **轨道遮罩** 还原透明通道（详见下方「后期处理」章节）。

### 应用场景

| 场景 | 说明 |
|------|------|
| **视频剪辑** | 将透明形象叠加到游戏实况、教程视频上 |
| **直播切片** | 为切片视频添加透明形象素材 |
| **短视频** | 制作 TikTok/抖音/B站 等平台的竖屏内容 |
| **联动合作** | 导出透明素材供其他创作者使用 |
| **表情包/贴纸** | 录制特定动作制作动态表情包 |

### macOS 用户

macOS 上可使用 **NDI** 或 **Syphon** 替代 Spout：

| 协议 | OBS 插件 | 说明 |
|------|----------|------|
| NDI | [obs-ndi](https://github.com/obs-ndi/obs-ndi) | 跨设备网络传输 |
| Syphon | [obs-syphon](https://github.com/zakk4223/obs-syphon) | macOS 原生共享 |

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

**卸载方法**：Windows 设置 → 应用 → 搜索 "OBS Alpha Packer" → 卸载

### macOS（推荐使用安装程序）

从 [Releases](https://github.com/sunflowerfa/alphaPacker/releases) 下载：

| 文件 | 说明 |
|------|------|
| `OBS-Alpha-Packer-x.x.x.pkg` | **安装程序（推荐）** |
| `obs-alpha-packer-macos.zip` | 便携版 ZIP |

**安装程序特性**：
- 双击 `.pkg` 即可安装
- 支持中英日三语界面
- 自动检测 OBS 是否运行
- 配套卸载脚本

**卸载方法**：双击 `uninstall.command` 脚本，或手动删除：
```
rm -rf ~/Library/Application\ Support/obs-studio/plugins/obs-alpha-packer.plugin
```

**手动安装（便携版）**：解压 ZIP 后将 `.plugin` 文件复制到：
```
~/Library/Application Support/obs-studio/plugins/
```

## 原理

```mermaid
flowchart LR
    subgraph 原始 [" 原始画面 (1920×1080) "]
        A[" RGBA 画面 "]
    end
    原始 -->|" 打包 "| 打包后
    subgraph 打包后 [" 打包后 (1920×2160) "]
        direction TB
        B1[" RGB 色彩<br/>(上半部分) "]
        B2[" Alpha 灰度<br/>(下半部分) "]
        B1 --- B2
    end
```

Alpha 通道以灰度图形式存储（白色=不透明，黑色=透明），后期可通过轨道遮罩恢复透明度。

打包方向按源的形状自动选择，始终沿短边叠放：

| 源形状 | 布局 | 示例 |
|--------|------|------|
| 横屏 / 方形（宽 ≥ 高） | 上下叠：上 RGB，下 Alpha | 1920×1080 → 1920×2160 |
| 竖屏（高 > 宽） | 左右并：左 RGB，右 Alpha | 1080×1920 → 2160×1920 |

竖屏若上下叠会得到 1080×3840 这类超高画面，很多硬件解码器（手机、浏览器、部分剪辑软件）不支持这么高的分辨率；左右并后两边都不超过 2160。

## 快速开始

### 1. 打开 Dock 面板

菜单栏 → **停靠窗口** → **Alpha Packer控制面板**

### 2. 配置录制

| 设置 | 说明 |
|------|------|
| **目标源** | 选择要录制的透明源（如 Spout、浏览器源等） |
| **输出目录** | 文件保存位置 |
| **编码器** | 推荐 NVENC HEVC 或 x264 |
| **码率控制** | 推荐 CBR |
| **码率** | 默认 20000 Kbps，按分辨率调整（见下表） |

### 3. 开始录制

点击 **开始录制** → 完成后点击 **停止录制**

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

## 推荐设置

**默认码率 20,000 Kbps (20 Mbps)**，适用于大多数场景。

| 源分辨率 | 打包后分辨率 | 推荐码率 (CBR) | 预估文件大小 (每分钟) |
|----------|-------------|----------------|----------------------|
| 720p (1280×720) | 1280×1440 | 8,000 - 12,000 Kbps | ~60 - 90 MB |
| 1080p (1920×1080) | 1920×2160 | 15,000 - 20,000 Kbps | ~110 - 150 MB |
| 2K (2560×1440) | 2560×2880 | 20,000 - 25,000 Kbps | ~150 - 190 MB |
| 4K (3840×2160) | 3840×4320 | 20,000 - 30,000 Kbps | ~150 - 225 MB |

> **提示**：打包后下半部分为灰度Alpha信源，信息量远小于彩色画面，码率不足时 Alpha 边缘可能出现色块。

| 用途 | 编码器 | 码率控制 | 码率 | 说明 |
|------|--------|----------|------|------|
| **推荐** | NVENC HEVC | CBR | 20,000 Kbps | 硬件加速，HEVC 压缩效率高 |
| **兼容性** | x264 | CBR | 20,000 Kbps | 软件编码，CPU 占用高，兼容性最好 |
| **小文件** | NVENC H.264 | CBR | 10,000 - 15,000 Kbps | 文件体积小，适合简单场景 |

## 支持的编码器

### NVIDIA (NVENC)

| 编码器 ID | 显示名称 | 格式 | 硬件要求 | 性能 | 质量 | 备注 |
|-----------|----------|------|----------|------|------|------|
| `obs_nvenc_h264_tex` | [HW] NVIDIA NVENC H.264 | H.264 | GTX 600+ | ★★★★★ | ★★★ | 兼容性最佳 |
| `jim_nvenc` | [HW] NVIDIA NVENC H.264 (Legacy) | H.264 | GTX 600+ | ★★★★★ | ★★★ | 旧版 NVENC |
| `obs_nvenc_hevc_tex` | [HW] NVIDIA NVENC HEVC | HEVC | GTX 900+ | ★★★★★ | ★★★★ | 高分辨率推荐 |
| `obs_nvenc_av1_tex` | [HW] NVIDIA NVENC AV1 | AV1 | RTX 4000+ | ★★★★★ | ★★★★★ | 最高质量 |

**插件配置**：4K+: `preset=p1, tune=ull` | 低分辨率: `preset=p4, tune=ll`

### AMD (AMF)

| 编码器 ID | 显示名称 | 格式 | 硬件要求 | 性能 | 质量 | 备注 |
|-----------|----------|------|----------|------|------|------|
| `h264_texture_amf` | [HW] AMD HW H.264 (AVC) | H.264 | RX 400+ | ★★★★ | ★★★ | VCN 编码 |
| `h265_texture_amf` | [HW] AMD HW H.265 (HEVC) | HEVC | RX 400+ | ★★★★ | ★★★★ | 高分辨率推荐 |
| `av1_texture_amf` | [HW] AMD HW AV1 | AV1 | RX 7000+ | ★★★★★ | ★★★★★ | VCN 4.0 |

**插件配置**：4K+: `preset=speed, usage=ultralowlatency` | 低分辨率: `preset=balanced, usage=lowlatency`

### Intel (QSV)

| 编码器 ID | 显示名称 | 格式 | 硬件要求 | 性能 | 质量 | 备注 |
|-----------|----------|------|----------|------|------|------|
| `obs_qsv11` | [HW] QuickSync H.264 | H.264 | 6代+ 核显 | ★★★★ | ★★★ | 最常用 |
| `obs_qsv11_hevc` | [HW] QuickSync HEVC | HEVC | 6代+ 核显 | ★★★★ | ★★★★ | 高分辨率推荐 |
| `obs_qsv11_av1` | [HW] QuickSync AV1 | AV1 | Arc 独显 | ★★★★★ | ★★★★★ | Arc 专属 |

**插件配置**：4K+: `target_usage=7, lookahead=false` | 低分辨率: `target_usage=4`

### Apple (VideoToolbox)

| 编码器 ID | 显示名称 | 格式 | 硬件要求 | 性能 | 质量 | 备注 |
|-----------|----------|------|----------|------|------|------|
| `com.apple.videotoolbox.videoencoder.ave.avc` | [HW] Apple VT H264 Hardware Encoder | H.264 | Apple Silicon/Intel Mac | ★★★★ | ★★★ | 最大高度 2304 |
| `com.apple.videotoolbox.videoencoder.ave.hevc` | [HW] Apple VT HEVC Hardware Encoder | HEVC | Apple Silicon/Intel Mac | ★★★★★ | ★★★★ | 推荐 |
| `com.apple.videotoolbox.videoencoder.prores` | [HW] Apple VT ProRes Hardware Encoder | ProRes | Apple Silicon | ★★★★★ | ★★★★★ | 最高质量 |

### 软件编码 (CPU)

| 编码器 ID | 显示名称 | 格式 | 硬件要求 | 性能 | 质量 | 备注 |
|-----------|----------|------|----------|------|------|------|
| `obs_x264` | [SW] x264 | H.264 | 任意 CPU | ★★ | ★★★★ | 通用兼容 |

**插件配置**：4K+: `preset=ultrafast, tune=zerolatency` | 2K-4K: `preset=superfast` | 低分辨率: `preset=veryfast`

### 性能对比

| 编码器 | 1080p 60fps | 4K 60fps | CPU 占用 | GPU 占用 |
|--------|-------------|----------|----------|----------|
| NVENC H.264 | ✅ 流畅 | ✅ 流畅 | <5% | 10-20% |
| NVENC HEVC | ✅ 流畅 | ✅ 流畅 | <5% | 10-25% |
| NVENC AV1 | ✅ 流畅 | ✅ 流畅 | <5% | 15-30% |
| AMF H.264 | ✅ 流畅 | ✅ 流畅 | <5% | 15-25% |
| AMF HEVC | ✅ 流畅 | ✅ 流畅 | <5% | 15-30% |
| QSV H.264 | ✅ 流畅 | ⚠️ 可能卡顿 | <5% | 核显 |
| QSV HEVC | ✅ 流畅 | ✅ 流畅 | <5% | 核显 |
| x264 | ⚠️ 可能卡顿 | ❌ 不推荐 | 60-100% | 0% |

### 编码器推荐

| 显卡类型 | 1080p | 4K | 最佳选择 |
|----------|-------|-----|----------|
| NVIDIA RTX 40 | NVENC H.264 | NVENC AV1 | ⭐ AV1 |
| NVIDIA RTX 30/20 | NVENC H.264 | NVENC HEVC | HEVC |
| NVIDIA GTX | NVENC H.264 | NVENC HEVC | HEVC |
| AMD RX 7000 | AMF H.264 | AMF AV1 | ⭐ AV1 |
| AMD RX 6000/5000 | AMF H.264 | AMF HEVC | HEVC |
| Intel Arc | QSV H.264 | QSV AV1 | ⭐ AV1 |
| Intel 核显 | QSV H.264 | QSV HEVC | HEVC |
| Apple Silicon | VT H.264 | VT HEVC | HEVC |
| 无独显 | x264 | ❌ | 降低分辨率 |

## 后期处理

在剪辑软件中恢复透明通道。两种布局的操作步骤相同，只有序列尺寸和图层位置不同。

> **先判断布局**：打开录制文件，彩色画面在上半部分就是**上下叠**（横屏/方形源），在左半部分就是**左右并**（竖屏源）。Alpha 灰度里白=不透明，黑=透明。
>
> | 布局 | 源尺寸示例 | 文件尺寸 | RGB 色彩 | Alpha 灰度 |
> |------|-----------|----------|----------|------------|
> | 上下叠 | 3840×2160 | 3840×4320 | 上半 | 下半 |
> | 左右并 | 1080×1920 | 2160×1920 | 左半 | 右半 |

下面以横屏 4K（3840×2160）和竖屏 1080×1920 为例，其他分辨率见文末速查表。

### Premiere Pro

1. **创建序列**：分辨率 = 源的原始尺寸，不是录制文件的尺寸
   - 上下叠：3840×2160（不是 3840×4320）
   - 左右并：1080×1920（不是 2160×1920）
2. **导入素材两次**：拖入时间线，取消音频链接只保留一份音轨
   ```
   V2: alpha_pack.mp4  ← Alpha 灰度层（遮罩）
   V1: alpha_pack.mp4  ← RGB 原色彩层（内容）
   ```
3. **调整 V2 位置**：效果控件 → 运动 → 位置
   - 上下叠：`1920.0, 0.0`
   - 左右并：`0.0, 960.0`
4. **调整 V1 位置**：效果控件 → 运动 → 位置
   - 上下叠：`1920.0, 2160.0`
   - 左右并：`1080.0, 960.0`
5. **应用轨道遮罩**：在 **V1（原色彩层）** 添加「轨道遮罩键」效果
   - 遮罩：选择 **视频 2**（Alpha 层）
   - 合成使用：**亮度遮罩**

### After Effects

1. **创建合成**：分辨率 = 源的原始尺寸
   - 上下叠：3840×2160
   - 左右并：1080×1920
2. **添加素材两次**：
   ```
   图层1: alpha_pack  ← Alpha 灰度层（遮罩，在上）
   图层2: alpha_pack  ← RGB 原色彩层（内容，在下）
   ```
3. **图层1 位置**：
   - 上下叠：`1920, 0`
   - 左右并：`0, 960`
4. **图层2 位置**：
   - 上下叠：`1920, 2160`
   - 左右并：`1080, 960`
5. **开启轨道遮罩列**：右键图层名称 → 列 → 模式
6. **设置遮罩**：图层2 的轨道遮罩选择 **「亮度遮罩 "图层1"」**
   - 图层1 会自动隐藏显示，如未隐藏可手动关闭眼睛图标

#### 修复黑边：预合成法（推荐）

> ⚠️ **重要**：AE 和 PR 的默认 Alpha 处理模式不同。如果不执行此步骤，半透明边缘会出现黑边。两种布局都需要。

在完成上述轨道遮罩设置后，执行以下步骤修复黑边：

1. **预合成**：选中两层视频（RGB 层和作为遮罩的 Alpha 层），右键选择 **"预合成 (Pre-compose)"**
   - 勾选 **"将所有属性移动到新合成"**
   - 命名如 "透明角色"
2. **应用效果**：选中预合成层，在效果面板搜索并添加 **"移除颜色遮罩 (Remove Color Matting)"** 效果
   - 位置：效果 → 通道 (Channel) → 移除颜色遮罩
   - 原理：该效果利用当前 Alpha 通道，反算并去除预乘的黑色背景，恢复正确的半透明色彩
3. **完成**：黑边立即消失

### 位置参数速查

PR 与 AE 的位置参数相同。设源的原始尺寸为 W×H（序列/合成也建成 W×H）：

| 布局 | Alpha 遮罩层位置 | RGB 内容层位置 |
|------|------------------|----------------|
| 上下叠（横屏/方形） | (W/2, 0) | (W/2, H) |
| 左右并（竖屏） | (0, H/2) | (W, H/2) |

常见分辨率：

| 源尺寸 | 布局 | 文件尺寸 | Alpha 遮罩层 | RGB 内容层 |
|--------|------|----------|--------------|------------|
| 3840×2160 | 上下叠 | 3840×4320 | (1920, 0) | (1920, 2160) |
| 1920×1080 | 上下叠 | 1920×2160 | (960, 0) | (960, 1080) |
| 2160×3840 | 左右并 | 4320×3840 | (0, 1920) | (2160, 1920) |
| 1080×1920 | 左右并 | 2160×1920 | (0, 960) | (1080, 960) |

## 滤镜模式（可选）

除了 Dock 面板，还可以使用滤镜模式配合其他录制插件：

1. 添加 **源克隆** → 选择透明源
2. 右键源克隆 → 滤镜 → 添加 **Alpha 通道打包器**
3. 使用 **Source Record** 等插件录制

## 构建

### 依赖

- CMake 3.16+
- OBS Studio (已安装)
- Qt6 (可选，用于 Dock 面板)
- **Windows**: Visual Studio 2019/2022
- **macOS**: Xcode Command Line Tools

### 构建命令

**Windows** (需要管理员权限安装):
```powershell
.\build.ps1             # 仅构建
.\build.ps1 -Install    # 构建并安装到 C:\ProgramData\obs-studio\plugins\
```

**macOS**:
```bash
./build.sh              # 仅构建
./build.sh install      # 构建并安装
```

### 构建安装程序

**Windows**（需要 [Inno Setup 6](https://jrsoftware.org/isdl.php)）：
```powershell
cd installer
.\build-installer.ps1
```

**macOS**（需要 Xcode Command Line Tools）：
```bash
cd installer/macos
./build-installer.sh
```

## 安装路径

### Windows（安装程序 & build.ps1）

安装到 OBS 官方推荐的系统级插件目录：

```
C:\ProgramData\obs-studio\plugins\
└── obs-alpha-packer\
    ├── bin\64bit\
    │   └── obs-alpha-packer.dll
    └── data\
        ├── alpha-packer.effect
        └── locale\
            ├── en-US.ini
            ├── ja-JP.ini
            └── zh-CN.ini
```

### macOS

```
~/Library/Application Support/obs-studio/plugins/
└── obs-alpha-packer.plugin/
```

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

## 贡献指南

欢迎参与项目开发！

### 报告问题

- 在 [Issues](https://github.com/sunflowerfa/alphaPacker/issues) 提交 Bug 报告或功能建议
- 请附上 OBS 版本、操作系统、插件版本等信息
- 如有报错，请附上 OBS 日志（帮助 → 日志文件 → 查看当前日志）

### 提交代码

1. **Fork** 本仓库
2. 创建功能分支：`git checkout -b feature/your-feature`
3. 提交更改：`git commit -m "Add: 功能描述"`
4. 推送分支：`git push origin feature/your-feature`
5. 创建 **Pull Request**

### 代码规范

- C/C++ 代码使用 **Tab 缩进**，遵循 OBS 风格的 `snake_case` 命名
- 提交信息使用祈使句，如 `Fix dock init crash`、`Add HEVC encoder support`
- PR 需包含：更改说明、测试方式、截图（如涉及 UI）

### 本地化

欢迎添加其他语言支持：

1. 复制 `data/locale/en-US.ini` 为新语言文件（如 `ja-JP.ini`）
2. 翻译所有字符串
3. 提交 PR

## 致谢

- [OBS Studio](https://obsproject.com/)
- [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin)
- [Inno Setup](https://jrsoftware.org/isinfo.php)

## 许可证

本项目基于 **GNU General Public License v3.0** 开源。

详见 [LICENSE](LICENSE) 文件。

```
Copyright (C) 2026 葵花fa (sunflowerfa)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
```
