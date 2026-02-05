# OBS Alpha Packer macOS 安装程序

## 构建安装程序

### 前置要求

1. **Xcode Command Line Tools** - 提供 `pkgbuild` 和 `productbuild`
   ```bash
   xcode-select --install
   ```

2. **CMake 3.16+**
   ```bash
   brew install cmake
   ```

3. **OBS Studio** - 已安装到 `/Applications/OBS.app`

### 构建步骤

```bash
cd installer/macos
./build-installer.sh
```

构建完成后，安装程序会生成在 `installer/macos/output/` 目录下。

### 参数

- `--skip-build`: 跳过插件构建，使用已有的 build 目录

```bash
./build-installer.sh --skip-build
```

## 安装程序功能

- ✅ 专业的 `.pkg` 安装包格式
- ✅ 双击即可安装
- ✅ 自动检测 OBS Studio 是否运行
- ✅ 中英日三语界面
- ✅ 配套卸载脚本
- ✅ 支持 Intel 和 Apple Silicon

## 安装位置

安装程序将文件安装到用户的 OBS 插件目录：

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

## 卸载

双击 `uninstall.command` 脚本即可卸载插件。

或手动删除：
```bash
rm -rf ~/Library/Application\ Support/obs-studio/plugins/obs-alpha-packer.plugin
```

## 目录结构

```
installer/macos/
├── build-installer.sh      # 构建脚本
├── Distribution.xml        # 安装包配置
├── uninstall.command       # 卸载脚本（双击运行）
├── scripts/
│   ├── preinstall          # 安装前脚本
│   └── postinstall         # 安装后脚本
├── resources/
│   ├── welcome.html        # 欢迎页面
│   └── conclusion.html     # 完成页面
└── output/                 # 输出目录
    ├── OBS-Alpha-Packer-x.x.x.pkg
    └── uninstall.command
```

## 代码签名（可选）

如需签名安装包以避免 Gatekeeper 警告：

```bash
# 签名 pkg
productsign --sign "Developer ID Installer: Your Name (TEAM_ID)" \
    output/OBS-Alpha-Packer-1.4.5.pkg \
    output/OBS-Alpha-Packer-1.4.5-signed.pkg

# 公证
xcrun notarytool submit output/OBS-Alpha-Packer-1.4.5-signed.pkg \
    --apple-id "your@email.com" \
    --password "app-specific-password" \
    --team-id "TEAM_ID" \
    --wait
```

> **注意**: 代码签名需要 Apple Developer Program 会员资格。
