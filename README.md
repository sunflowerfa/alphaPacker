# Sunflowerfa - OBS Alpha Packer

🇺🇸 **English** | **[🇨🇳 中文](README_zh-CN.md)** | **[🇯🇵 日本語](README_ja-JP.md)**

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-blue)](https://github.com/sunflowerfa/alphaPacker/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-orange)](LICENSE)

> Record transparent videos with H.264/HEVC — Small files, GPU acceleration, perfect Alpha channel preservation

Packs RGBA frames into "RGB + Alpha" structure for recording with standard encoders. Restore transparency in post-production using track mattes.

| Comparison | ProRes 4444 | Green Screen | Sunflowerfa Alpha Packer |
|------------|-------------|--------------|--------------------------|
| 1 min 4K file | ~15 GB | ~300 MB | **~400 MB** |
| Hardware Accel | macOS only | Yes | **Yes** |
| Alpha Quality | Perfect | Edge loss | **Perfect** |
| Semi-transparency | Yes | No | **Yes** |

**Author**: Sunflowerfa | **Platform**: Windows / macOS

## Features

- Record transparent video using standard encoders (no ProRes/MOV required)
- Hardware-accelerated encoding (NVENC/QSV/AMF/VideoToolbox)
- Automatic resolution limit detection and smart handling
- Built-in Dock control panel for easy operation
- Multi-language support (English, Chinese, Japanese)
- Windows installer for one-click install/uninstall

---

## Installation

### Windows (Installer Recommended)

Download from [Releases](https://github.com/sunflowerfa/alphaPacker/releases):

| File | Description |
|------|-------------|
| `OBS-Alpha-Packer-Setup-x.x.x.exe` | **Installer (Recommended)** |
| `obs-alpha-packer-windows-x64.zip` | Portable ZIP |

**Installer Features**:
- Auto-detects OBS installation directory
- Multi-language interface
- Auto-creates uninstaller

**Uninstall**:
- Windows Settings → Apps → Search "OBS Alpha Packer" → Uninstall

### macOS

Download `obs-alpha-packer-macos.zip` from [Releases](https://github.com/sunflowerfa/alphaPacker/releases), extract and copy the `.plugin` file to:

```
~/Library/Application Support/obs-studio/plugins/
```

---

## How It Works

```
Original (1920x1080)              Packed (1920x2160)
┌─────────────────┐              ┌─────────────────┐
│                 │              │   RGB Color     │
│   RGBA Frame    │      →       │   (Top Half)    │
│                 │              ├─────────────────┤
└─────────────────┘              │   Alpha Gray    │
                                 │   (Bottom Half) │
                                 └─────────────────┘
```

The Alpha channel is stored as a grayscale image in the bottom half (white=opaque, black=transparent). Restore transparency in post-production using track mattes.

---

## Quick Start

### 1. Open Dock Panel

Menu → **View** → **Alpha Packer**

### 2. Configure Recording

| Setting | Description |
|---------|-------------|
| **Target Source** | Select the transparent source to record (e.g., Spout, Browser Source) |
| **Output Directory** | File save location |
| **Encoder** | Recommended: NVENC HEVC or x264 |
| **Rate Control** | Recommended: CQP |
| **CQP Value** | 15-20 (lower = higher quality) |

### 3. Start Recording

Click **Start Recording** → Click **Stop Recording** when done

---

## Resolution Support

### Automatic Handling

The plugin automatically detects and handles resolution limits:

| Source Resolution | Packed | Handling |
|-------------------|--------|----------|
| 1080p (1920×1080) | 1920×2160 | Direct recording |
| 4K (3840×2160) | 3840×4320 | Direct recording |
| 8K (7680×4320) | 7680×8640 | Auto-scaling |

### 8K Source Handling

When packed 8K height exceeds NVENC limit (8192):

1. **Auto fallback**: x264 → NVENC HEVC/AV1
2. **Auto scaling**: Proportionally scale to fit within 8192 (~5% resolution loss)
3. **Complete frame**: No cropping, preserves full content

---

## Recommended Settings

| Use Case | Encoder | Rate Control | Value | Notes |
|----------|---------|--------------|-------|-------|
| **High Quality** | NVENC HEVC | CQP | 15-18 | Recommended, hardware accelerated |
| **Compatibility** | x264 | CQP | 18-22 | Software encoding, high CPU usage |
| **Small File** | NVENC H.264 | CBR | 10-20 Mbps | Smaller file size |

---

## Post-Production

Restore transparency in editing software.

> **File Structure**: For a 4K source (3840×2160), the packed file is 3840×4320 (double height). Top half is RGB color, bottom half is Alpha grayscale (white=opaque, black=transparent).

### Premiere Pro

For 4K project (scale proportionally for 1080p/2K):

1. **Create Sequence**: Resolution 3840×2160 (original size, not 4320)
2. **Import footage twice**: Drag to timeline, unlink audio keeping only one track
   ```
   V2: alpha_pack.mp4  ← Alpha grayscale layer (matte)
   V1: alpha_pack.mp4  ← RGB color layer (content)
   ```
3. **Adjust V2 Position**: Effect Controls → Motion → Position = `1920.0, 0.0`
4. **Adjust V1 Position**: Effect Controls → Motion → Position = `1920.0, 2160.0`
5. **Apply Track Matte**: Add "Track Matte Key" effect to **V1 (content layer)**
   - Matte: Select **Video 2** (Alpha layer)
   - Composite Using: **Matte Luma**

### After Effects

For 4K composition:

1. **Create Composition**: Resolution 3840×2160
2. **Add footage twice**:
   ```
   Layer 1: alpha_pack  ← Alpha grayscale layer (matte, on top)
   Layer 2: alpha_pack  ← RGB color layer (content, below)
   ```
3. **Layer 1 Position**: `1920, 0`
4. **Layer 2 Position**: `1920, 2160`
5. **Enable Track Matte column**: Right-click layer name → Columns → Modes
6. **Set Matte**: Layer 2's track matte select **"Luma Matte 'Layer 1'"**

#### Fix Black Edges: Pre-compose Method (Recommended)

> **Important**: AE and PR have different default Alpha handling modes. Without this step, semi-transparent edges will have black fringing.

After completing the track matte setup:

1. **Pre-compose**: Select both layers, right-click → **"Pre-compose"**
   - Check **"Move all attributes into the new composition"**
   - Name it something like "Transparent Character"
2. **Apply Effect**: Select the pre-comp layer, search and add **"Remove Color Matting"** effect
   - Location: Effect → Channel → Remove Color Matting
   - This effect uses the Alpha channel to reverse-calculate and remove the premultiplied black background
3. **Done**: Black edges disappear immediately

### DaVinci Resolve

For 4K timeline:

1. **Create Timeline**: Resolution 3840×2160
2. **Place footage twice**
3. **Track 2 (top) Position Y**: **-1080** (offset up by half sequence height)
4. **Track 1 (bottom) Position Y**: **+1080** (offset down)
5. **Track 1 Composite**: Enable "Use Track Matte", select Track 2 as source

### Position Reference (4K 3840×2160)

| Software | Alpha Matte Layer Position | RGB Content Layer Position | Matte Setting |
|----------|---------------------------|---------------------------|---------------|
| Premiere Pro | (1920, 0) | (1920, 2160) | Content layer add Track Matte Key |
| After Effects | (1920, 0) | (1920, 2160) | Content layer select Luma Matte |
| DaVinci Resolve | Y = -1080 | Y = +1080 | Content layer use Track Matte |

> **Other resolutions**: Scale position values proportionally. For 1080p source, X center is 960, Y offset is 1080.

---

## Filter Mode (Optional)

Besides the Dock panel, you can use filter mode with other recording plugins:

1. Add **Source Clone** → Select transparent source
2. Right-click Source Clone → Filters → Add **Alpha Channel Packer**
3. Use **Source Record** or similar plugins to record

---

## Building

### Dependencies

- CMake 3.16+
- OBS Studio (installed)
- Qt6 (optional, for Dock panel)
- **Windows**: Visual Studio 2019/2022
- **macOS**: Xcode Command Line Tools

### Build Commands

**Windows** (requires admin for install):
```powershell
.\build.ps1             # Build only
.\build.ps1 -Install    # Build and install to C:\ProgramData\obs-studio\plugins\
```

**macOS**:
```bash
./build.sh              # Build only
./build.sh install      # Build and install
```

### Build Installer (Windows)

```powershell
cd installer
.\build-installer.ps1
```

Requires [Inno Setup 6](https://jrsoftware.org/isdl.php).

---

## Installation Paths

### Windows (Installer & build.ps1)

Installed to OBS recommended system-level plugin directory:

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

---

## FAQ

**Q: Preview is black?**
A: Check if target source is selected and has content output.

**Q: Where are recording files?**
A: In the output directory, filename: `alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: 8K recording fails?**
A: 8K packed exceeds encoder limits; plugin auto-scales (~5% resolution loss). If still failing, reduce source resolution.

**Q: Encoder error?**
A: Plugin auto-detects and falls back to compatible encoder. If x264 fails, tries NVENC HEVC.

**Q: How to uninstall?**
A: Windows Settings → Apps → Search "OBS Alpha Packer" → Uninstall

**Q: What transparent sources are supported?**
A: Spout, NDI, Browser Source, PNG images, Alpha videos, some game captures, etc.

---

## Contributing

Contributions are welcome!

### Reporting Issues

- Submit bug reports or feature requests on [Issues](https://github.com/sunflowerfa/alphaPacker/issues)
- Include OBS version, OS, plugin version
- Attach OBS logs if errors occur (Help → Log Files → View Current Log)

### Submitting Code

1. **Fork** this repository
2. Create feature branch: `git checkout -b feature/your-feature`
3. Commit changes: `git commit -m "Add: feature description"`
4. Push branch: `git push origin feature/your-feature`
5. Create **Pull Request**

### Code Style

- C/C++ uses **Tab indentation**, follows OBS-style `snake_case` naming
- Commit messages use imperative mood: `Fix dock init crash`, `Add HEVC encoder support`
- PRs should include: change description, test method, screenshots (if UI changes)

### Localization

Help add language support:

1. Copy `data/locale/en-US.ini` to new language file (e.g., `ja-JP.ini`)
2. Translate all strings
3. Submit PR

---

## Acknowledgments

- [OBS Studio](https://obsproject.com/)
- [Inno Setup](https://jrsoftware.org/isinfo.php)

---

## License

This project is licensed under **GNU General Public License v3.0**.

See [LICENSE](LICENSE) file for details.

```
Copyright (C) 2026 Sunflowerfa

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
```
