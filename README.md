# OBS Alpha Packer

[![Build](https://github.com/YOUR_USERNAME/obs-alpha-packer/actions/workflows/build.yml/badge.svg)](https://github.com/YOUR_USERNAME/obs-alpha-packer/actions/workflows/build.yml)

将透明视频的 Alpha 通道打包到画面下半部分，实现用标准编码器 (H.264/HEVC) 录制透明视频。

**支持平台**: Windows / macOS

## 下载

从 [GitHub Actions](../../actions/workflows/build.yml) 下载最新构建，或从 [Releases](../../releases) 下载正式版本。

| 平台 | 文件 |
|------|------|
| Windows x64 | `obs-alpha-packer-windows-x64.zip` |
| macOS | `obs-alpha-packer-macos.zip` |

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

---

## 快速开始

### 安装

**macOS**:
```bash
cd obs-alpha-packer
OBS_APP_PATH="/Applications/OBS.app" ./build.sh install
```

**Windows**:
```powershell
cd obs-alpha-packer
.\build.ps1 -Install
```

### 使用

本插件提供两种功能：

| 功能 | 说明 |
|------|------|
| **Alpha 打包录制源** | 独立源，内置录制（推荐） |
| **Alpha 通道打包器 (滤镜)** | 传统滤镜，需配合 Source Record |

---

## 方式一：Alpha 打包录制源（推荐）

无需第三方插件，一站式解决方案。

### 步骤

1. **添加源**：来源 → `+` → **Alpha 打包录制源**

2. **配置**：
   | 设置 | 说明 |
   |------|------|
   | 目标源 | 选择要录制的透明源 |
   | 输出目录 | 文件保存位置 |
   | 编码器 | 推荐 x264 或硬件编码 |
   | 码率控制 | 推荐 CQP |
   | CQP 值 | 15-20（越小质量越高） |

3. **录制**：点击 **开始录制** → 完成后点击 **停止录制**

### 预览

添加后预览窗口显示打包画面：
- 上半部分：原始彩色
- 下半部分：Alpha 灰度（白=不透明，黑=透明）

---

## 方式二：Alpha 通道打包器（滤镜）

适合已有 Source Record 插件的用户。

1. 添加 **源克隆** → 选择透明源
2. 右键源克隆 → 滤镜 → 添加 **Alpha 通道打包器 (滤镜)**
3. 添加 **Source Record** 滤镜进行录制

---

## 后期处理

在剪辑软件中恢复透明通道：

### Premiere Pro

```
V2 (内容层):
  - Crop: Bottom 50%
  - Track Matte Key:
    - Matte: Video 1
    - Composite Using: Matte Luma

V1 (遮罩层):
  - Crop: Top 50%
```

### 通用步骤

1. 视频复制两份，上下叠放
2. 上层：裁剪下半部分 (Bottom 50%)
3. 下层：裁剪上半部分 (Top 50%)
4. 上层应用轨道遮罩，使用下层作为亮度遮罩

---

## 推荐设置

| 用途 | 编码器 | 码率控制 | 参数 |
|------|--------|----------|------|
| 高质量 | x264 / HEVC | CQP | 15-18 |
| 平衡 | H.264 硬件 | CQP | 18-22 |
| 小文件 | H.264 硬件 | CBR | 10-20 Mbps |

---

## 构建

### 依赖

- CMake 3.16+
- OBS Studio (已安装)
- **Windows**: Visual Studio 2019/2022
- **macOS**: Xcode Command Line Tools

### 构建命令

**macOS**:
```bash
./build.sh              # 仅构建
./build.sh install      # 构建并安装

# 指定 OBS 路径
OBS_APP_PATH="/path/to/OBS.app" ./build.sh install
```

**Windows**:
```powershell
.\build.ps1             # 仅构建
.\build.ps1 -Install    # 构建并安装

# 指定 OBS 路径
.\build.ps1 -Install -OBSPath "D:\OBS Studio"
```

### 手动构建

```bash
mkdir build && cd build

# Windows
cmake .. -G "Visual Studio 17 2022" -A x64 -DOBS_DIR="C:\Program Files\obs-studio"
cmake --build . --config Release

# macOS
cmake .. -DOBS_APP_PATH=/Applications/OBS.app
cmake --build . --config Release
```

---

## 安装路径

### Windows

```
%APPDATA%\obs-studio\plugins\obs-alpha-packer\
├── bin\64bit\
│   └── obs-alpha-packer.dll
└── data\
    ├── alpha-packer.effect
    └── locale\
        ├── en-US.ini
        └── zh-CN.ini
```

### macOS

```
~/Library/Application Support/obs-studio/plugins/
└── obs-alpha-packer.plugin/
    └── Contents/
        ├── Info.plist
        ├── MacOS/
        │   └── obs-alpha-packer
        └── Resources/
            ├── alpha-packer.effect
            └── locale/
                ├── en-US.ini
                └── zh-CN.ini
```

---

## 项目结构

```
obs-alpha-packer/
├── CMakeLists.txt          # CMake 配置
├── build.sh                # macOS 构建脚本
├── build.ps1               # Windows 构建脚本
├── src/
│   └── alpha-packer.c      # 插件源码
├── data/
│   ├── alpha-packer.effect # GPU 着色器
│   └── locale/
│       ├── en-US.ini
│       └── zh-CN.ini
└── cmake/macos/
    └── Info.plist.in
```

---

## 常见问题

**Q: 预览黑屏？**
A: 检查是否选择了目标源，且目标源有内容。

**Q: 录制文件在哪？**
A: 在设置的输出目录，文件名为 `alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: 支持哪些透明源？**
A: 浏览器源、PNG 图像、带 Alpha 的视频、部分游戏捕获、NDI 等。

---

## 许可证

MIT License
