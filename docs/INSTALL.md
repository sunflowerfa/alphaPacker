# OBS Alpha Packer 安装指南

## Windows 安装

### 方法一：下载预编译版本（推荐）

1. 前往 [GitHub Actions](../../actions/workflows/build.yml) 页面
2. 点击最新的成功构建
3. 在 "Artifacts" 部分下载 `obs-alpha-packer-windows-x64.zip`
4. 解压 ZIP 文件
5. 将 `obs-alpha-packer` 文件夹复制到：
   ```
   %APPDATA%\obs-studio\plugins\
   ```

   完整路径示例：
   ```
   C:\Users\<用户名>\AppData\Roaming\obs-studio\plugins\obs-alpha-packer\
   ```

6. 最终目录结构应为：
   ```
   %APPDATA%\obs-studio\plugins\
   └── obs-alpha-packer\
       ├── bin\
       │   └── 64bit\
       │       └── obs-alpha-packer.dll
       └── data\
           ├── alpha-packer.effect
           └── locale\
               ├── en-US.ini
               └── zh-CN.ini
   ```

7. 重启 OBS Studio

### 方法二：手动编译

#### 前提条件

- Windows 10/11 64位
- [Visual Studio 2019 或 2022](https://visualstudio.microsoft.com/) (带 C++ 桌面开发工作负载)
- [CMake 3.16+](https://cmake.org/download/)
- [Qt 6.x](https://www.qt.io/download-qt-installer) (可选，用于 Dock 面板)
- [OBS Studio](https://obsproject.com/download) 已安装

#### 编译步骤

1. 打开 PowerShell，进入项目目录：
   ```powershell
   cd path\to\obs-alpha-packer
   ```

2. 运行构建脚本：
   ```powershell
   .\build.ps1 -Install
   ```

   或者指定 OBS 路径：
   ```powershell
   .\build.ps1 -Install -OBSPath "D:\OBS Studio"
   ```

3. 重启 OBS Studio

---

## macOS 安装

### 方法一：下载预编译版本

1. 下载 `obs-alpha-packer-macos.zip`
2. 解压并将 `obs-alpha-packer.plugin` 复制到：
   ```
   ~/Library/Application Support/obs-studio/plugins/
   ```

3. 重启 OBS Studio

### 方法二：手动编译

```bash
# 安装依赖
brew install cmake qt@6

# 克隆 OBS SDK（如果没有）
git clone --depth 1 https://github.com/obsproject/obs-studio.git ../obs-studio-sdk

# 编译
./build.sh

# 安装
cp -R build/obs-alpha-packer.plugin ~/Library/Application\ Support/obs-studio/plugins/
```

---

## 使用说明

### 插件功能

1. **Alpha Packer 控制面板**：在 OBS 菜单 `视图` → `Dock面板` → `Alpha Packer` 中打开

2. **主要功能**：
   - 选择要录制的源（支持场景、媒体源、浏览器源等）
   - 将 RGBA 通道打包为上下布局的单帧视频
   - 支持多种编码器（x264、HEVC、ProRes 等）
   - 直接录制为 MP4/MOV 文件

### 录制设置建议

| 分辨率 | 推荐帧率 | 推荐编码器 |
|--------|---------|-----------|
| 1080p Alpha (1920x2160) | 60fps | HEVC 硬件 / x264 |
| 4K Alpha (3840x4320) | 30fps | HEVC 硬件 / x264 |
| 4K Alpha (3840x4320) | 60fps | x264 (可能掉帧) |

### 输出格式

- **分辨率**：高度为源分辨率的 2 倍
- **布局**：上半部分为 RGB，下半部分为 Alpha
- **用途**：用于 After Effects、Premiere Pro 等软件进行后期合成

---

## 故障排除

### 插件未加载

1. 确认文件位置正确
2. 检查 OBS 日志：`帮助` → `日志文件` → `查看当前日志`
3. 搜索 `obs-alpha-packer` 相关信息

### 录制掉帧

1. 降低帧率到 30fps
2. 使用 x264 编码器代替硬件编码器
3. 降低输出分辨率缩放比例

### 录制无法启动

1. 确认录制路径存在且可写
2. 检查编码器是否可用
3. 查看 OBS 日志获取详细错误信息
