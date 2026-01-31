# OBS Alpha Packer 安装程序

## 构建安装程序

### 前置要求

1. **Inno Setup 6** - 下载地址: https://jrsoftware.org/isdl.php
2. **Visual Studio 2019/2022** - 用于构建插件
3. **CMake 3.16+**

### 构建步骤

```powershell
cd installer
.\build-installer.ps1
```

构建完成后，安装程序会生成在 `installer\output\` 目录下。

### 参数

- `-SkipBuild`: 跳过插件构建，使用已有的 build 目录

```powershell
.\build-installer.ps1 -SkipBuild
```

## 安装程序功能

- ✅ 自动检测 OBS Studio 安装位置
- ✅ 中英文双语支持
- ✅ 验证 OBS 安装目录有效性
- ✅ 自动创建卸载程序
- ✅ 在"添加/删除程序"中显示

## 安装位置

安装程序会将文件安装到 OBS 目录：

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

## 自定义图标

将 256x256 的 .ico 文件放置为 `installer\icon.ico` 即可自定义安装程序图标。

## 目录结构

```
installer/
├── obs-alpha-packer.iss    # Inno Setup 脚本
├── build-installer.ps1      # 构建脚本
├── icon.ico                 # 安装程序图标 (可选)
├── files/                   # 构建时自动生成
│   ├── obs-alpha-packer.dll
│   └── data/
└── output/                  # 安装程序输出目录
    └── OBS-Alpha-Packer-Setup-x.x.x.exe
```
