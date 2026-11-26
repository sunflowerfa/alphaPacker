# Sunflowerfa - OBS Alpha Packer

🇺🇸 **English** | **[🇨🇳 中文](README_zh-CN.md)** | **[🇯🇵 日本語](README_ja-JP.md)**

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-blue)](https://github.com/sunflowerfa/alphaPacker/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-orange)](LICENSE)

> 🎬 **Record transparent videos with H.264/HEVC** — Small files, GPU acceleration, perfect Alpha channel preservation

Packs RGBA frames into "RGB + Alpha" structure for recording with standard encoders. Restore transparency in post-production using track mattes.

| Comparison | ProRes 4444 | Green Screen | Sunflowerfa Alpha Packer |
|------------|-------------|--------------|--------------------------|
| 1 min 4K file | ~15 GB | ~300 MB | **~200 MB** |
| Hardware Accel | ⚠️ macOS only | ✅ | ✅ |
| Alpha Quality | Perfect | Edge loss | **Perfect** |
| Semi-transparency | ✅ | ❌ | **✅** |

**Author**: Sunflowerfa | **Platform**: Windows / macOS

## Features

- ✅ Record transparent video using standard encoders (no ProRes/MOV required)
- ✅ Hardware-accelerated encoding (NVENC/QSV/AMF/VideoToolbox)
- ✅ Automatic resolution limit detection and smart handling
- ✅ Built-in Dock control panel for easy operation
- ✅ Multi-language support (English, Chinese, Japanese)
- ✅ Windows / macOS installer for one-click install/uninstall

## Typical Use Case: VTuber Recording

Here's a typical workflow for VTubers to record transparent avatar footage using this plugin:

### Workflow Diagram

```mermaid
flowchart LR
    A[" VTuber Software<br/>(Transparent BG Output)<br/>───────────<br/>VTube Studio<br/>VSeeFace<br/>Live2D Cubism "] -->|" Spout/NDI<br/>Transparent Stream "| B[" OBS Studio<br/>(Spout2 Capture)<br/>───────────<br/>Select Spout Source<br/>as Target Source "]
    B -->|" Alpha Packer<br/>Pack & Record "| C[" Transparent Video<br/>(MP4)<br/>───────────<br/>Restore Alpha<br/>in Post-Production "]
```

### Step-by-Step Guide

#### 1. VTuber Software Setup

Enable **Spout output** (transparent background) in your VTuber software:

| Software | Setting Location |
|----------|------------------|
| **VTube Studio** | Settings → Output → Enable Spout2 |
| **VSeeFace** | Settings → Enable Spout Output |
| **Live2D Cubism** | Output Settings → Spout |
| **VMagicMirror** | Settings → Spout Output |

> **Tip**: Make sure the background is set to transparent, not green screen or solid color.

#### 2. Upgrade Spout Output Resolution (Optional)

VTube Studio's default Spout output resolution is relatively low. Use the [VTS_HDSpout](https://github.com/xiaoye97/VTS_HDSpout) plugin to upgrade the output resolution to 4K:

1. Download and install the VTS_HDSpout plugin ([Installation tutorial](https://www.bilibili.com/video/BV1Bg4y177Jg))
2. Enable the plugin in VTube Studio
3. Set Spout output resolution to 3840×2160

> **Tip**: Higher Spout output resolution means sharper recorded footage. 4K output is recommended when hardware performance allows.

#### 3. Add Spout Source in OBS

1. Install [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin)
2. In OBS, Add Source → **Spout2 Capture**
3. Select your VTuber software's Spout output

#### 4. Record with Alpha Packer

1. Open Dock panel (Docks → Alpha Packer Control Panel)
2. **Target Source**: Select the Spout2 Capture source
3. Configure encoder and bitrate
4. Click **Start Recording**

#### 5. Post-Production

After recording, use **Track Matte** in your editing software to restore transparency (see "Post-Production" section below).

### Use Cases

| Scenario | Description |
|----------|-------------|
| **Video Editing** | Overlay transparent avatar on gameplay, tutorials |
| **Stream Clips** | Add avatar footage to highlight clips |
| **Short-form Content** | Create TikTok/YouTube Shorts with transparent avatar |
| **Collaborations** | Export transparent assets for other creators |
| **Emotes/Stickers** | Record specific actions for animated emotes |

### macOS Users

On macOS, use **NDI** or **Syphon** instead of Spout:

| Protocol | OBS Plugin | Description |
|----------|------------|-------------|
| NDI | [obs-ndi](https://github.com/obs-ndi/obs-ndi) | Cross-device network streaming |
| Syphon | [obs-syphon](https://github.com/zakk4223/obs-syphon) | macOS native sharing |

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

**Uninstall**: Windows Settings → Apps → Search "OBS Alpha Packer" → Uninstall

### macOS (Installer Recommended)

Download from [Releases](https://github.com/sunflowerfa/alphaPacker/releases):

| File | Description |
|------|-------------|
| `OBS-Alpha-Packer-x.x.x.pkg` | **Installer (Recommended)** |
| `obs-alpha-packer-macos.zip` | Portable ZIP |

**Installer Features**:
- Double-click `.pkg` to install
- Multi-language interface
- Auto-detects if OBS is running
- Includes uninstall script

**Uninstall**: Double-click `uninstall.command` script, or manually delete:
```
rm -rf ~/Library/Application\ Support/obs-studio/plugins/obs-alpha-packer.plugin
```

**Manual Install (Portable)**: Extract ZIP and copy `.plugin` file to:
```
~/Library/Application Support/obs-studio/plugins/
```

## How It Works

```mermaid
flowchart LR
    subgraph Original [" Original Frame (1920×1080) "]
        A[" RGBA Frame "]
    end
    Original -->|" Pack "| Packed
    subgraph Packed [" Packed Frame (1920×2160) "]
        direction TB
        B1[" RGB Color<br/>(Top Half) "]
        B2[" Alpha Grayscale<br/>(Bottom Half) "]
        B1 --- B2
    end
```

The Alpha channel is stored as a grayscale image (white=opaque, black=transparent). Restore transparency in post-production using track mattes.

The packing direction is chosen from the source shape, always stacking along the short side:

| Source shape | Layout | Example |
|--------------|--------|---------|
| Landscape / square (width ≥ height) | Top-bottom: RGB top, Alpha bottom | 1920×1080 → 1920×2160 |
| Portrait (height > width) | Side-by-side: RGB left, Alpha right | 1080×1920 → 2160×1920 |

Stacking a portrait source vertically would produce frames like 1080×3840, which many hardware decoders (phones, browsers, some editors) cannot play; side-by-side keeps both dimensions at or below 2160.

## Quick Start

### 1. Open Dock Panel

Menu → **Docks** → **Alpha Packer Control Panel**

### 2. Configure Recording

| Setting | Description |
|---------|-------------|
| **Target Source** | Select the transparent source to record (e.g., Spout, Browser Source) |
| **Output Directory** | File save location |
| **Encoder** | Recommended: NVENC HEVC or x264 |
| **Rate Control** | Recommended: CBR |
| **Bitrate** | Default 20,000 Kbps, adjust by resolution (see table below) |

### 3. Start Recording

Click **Start Recording** → Click **Stop Recording** when done

## Resolution Support

### Automatic Handling

The plugin automatically detects and handles resolution limits:

| Source Resolution | Packed | Handling |
|-------------------|--------|----------|
| 1080p (1920×1080) | 1920×2160 | ✅ Direct recording |
| 4K (3840×2160) | 3840×4320 | ✅ Direct recording |
| 8K (7680×4320) | 7680×8640 | ⚠️ Auto-scaling |

### 8K Source Handling

When packed 8K height exceeds NVENC limit (8192):

1. **Auto fallback**: x264 → NVENC HEVC/AV1
2. **Auto scaling**: Proportionally scale to fit within 8192 (~5% resolution loss)
3. **Complete frame**: No cropping, preserves full content

```
8K Source Processing:
7680×4320 → Pack → 7680×8640 → Auto-scale → 7280×8192 → NVENC HEVC Record
```

## Recommended Settings

**Default bitrate: 20,000 Kbps (20 Mbps)**, sufficient for most scenarios.

| Source Resolution | Packed Resolution | Recommended Bitrate (CBR) | Est. File Size (per min) |
|-------------------|-------------------|---------------------------|--------------------------|
| 720p (1280×720) | 1280×1440 | 8,000 - 12,000 Kbps | ~60 - 90 MB |
| 1080p (1920×1080) | 1920×2160 | 15,000 - 20,000 Kbps | ~110 - 150 MB |
| 2K (2560×1440) | 2560×2880 | 20,000 - 25,000 Kbps | ~150 - 190 MB |
| 4K (3840×2160) | 3840×4320 | 20,000 - 30,000 Kbps | ~150 - 225 MB |

> **Tip**: The bottom half of the packed frame is a grayscale Alpha map with less information than the color portion. Insufficient bitrate may cause blocking artifacts on Alpha edges.

| Use Case | Encoder | Rate Control | Bitrate | Notes |
|----------|---------|--------------|---------|-------|
| **Recommended** | NVENC HEVC | CBR | 20,000 Kbps | Hardware accelerated, HEVC is more efficient |
| **Compatibility** | x264 | CBR | 20,000 Kbps | Software encoding, high CPU usage, best compatibility |
| **Small File** | NVENC H.264 | CBR | 10,000 - 15,000 Kbps | Smaller file size, suitable for simple scenes |

## Supported Encoders

### NVIDIA (NVENC)

| Encoder ID | Display Name | Format | Requirements | Performance | Quality | Notes |
|------------|--------------|--------|--------------|-------------|---------|-------|
| `obs_nvenc_h264_tex` | [HW] NVIDIA NVENC H.264 | H.264 | GTX 600+ | ★★★★★ | ★★★ | Best compatibility |
| `jim_nvenc` | [HW] NVIDIA NVENC H.264 (Legacy) | H.264 | GTX 600+ | ★★★★★ | ★★★ | Legacy NVENC |
| `obs_nvenc_hevc_tex` | [HW] NVIDIA NVENC HEVC | HEVC | GTX 900+ | ★★★★★ | ★★★★ | Recommended for high-res |
| `obs_nvenc_av1_tex` | [HW] NVIDIA NVENC AV1 | AV1 | RTX 4000+ | ★★★★★ | ★★★★★ | Best quality |

**Plugin Settings**: 4K+: `preset=p1, tune=ull` | Lower res: `preset=p4, tune=ll`

### AMD (AMF)

| Encoder ID | Display Name | Format | Requirements | Performance | Quality | Notes |
|------------|--------------|--------|--------------|-------------|---------|-------|
| `h264_texture_amf` | [HW] AMD HW H.264 (AVC) | H.264 | RX 400+ | ★★★★ | ★★★ | VCN encoding |
| `h265_texture_amf` | [HW] AMD HW H.265 (HEVC) | HEVC | RX 400+ | ★★★★ | ★★★★ | Recommended for high-res |
| `av1_texture_amf` | [HW] AMD HW AV1 | AV1 | RX 7000+ | ★★★★★ | ★★★★★ | VCN 4.0 |

**Plugin Settings**: 4K+: `preset=speed, usage=ultralowlatency` | Lower res: `preset=balanced, usage=lowlatency`

### Intel (QSV)

| Encoder ID | Display Name | Format | Requirements | Performance | Quality | Notes |
|------------|--------------|--------|--------------|-------------|---------|-------|
| `obs_qsv11` | [HW] QuickSync H.264 | H.264 | 6th Gen+ iGPU | ★★★★ | ★★★ | Most common |
| `obs_qsv11_hevc` | [HW] QuickSync HEVC | HEVC | 6th Gen+ iGPU | ★★★★ | ★★★★ | Recommended for high-res |
| `obs_qsv11_av1` | [HW] QuickSync AV1 | AV1 | Arc dGPU | ★★★★★ | ★★★★★ | Arc exclusive |

**Plugin Settings**: 4K+: `target_usage=7, lookahead=false` | Lower res: `target_usage=4`

### Apple (VideoToolbox)

| Encoder ID | Display Name | Format | Requirements | Performance | Quality | Notes |
|------------|--------------|--------|--------------|-------------|---------|-------|
| `com.apple.videotoolbox.videoencoder.ave.avc` | [HW] Apple VT H264 Hardware Encoder | H.264 | Apple Silicon/Intel Mac | ★★★★ | ★★★ | Max height 2304 |
| `com.apple.videotoolbox.videoencoder.ave.hevc` | [HW] Apple VT HEVC Hardware Encoder | HEVC | Apple Silicon/Intel Mac | ★★★★★ | ★★★★ | Recommended |
| `com.apple.videotoolbox.videoencoder.prores` | [HW] Apple VT ProRes Hardware Encoder | ProRes | Apple Silicon | ★★★★★ | ★★★★★ | Highest quality |

### Software (CPU)

| Encoder ID | Display Name | Format | Requirements | Performance | Quality | Notes |
|------------|--------------|--------|--------------|-------------|---------|-------|
| `obs_x264` | [SW] x264 | H.264 | Any CPU | ★★ | ★★★★ | Universal fallback |

**Plugin Settings**: 4K+: `preset=ultrafast, tune=zerolatency` | 2K-4K: `preset=superfast` | Lower res: `preset=veryfast`

### Performance Comparison

| Encoder | 1080p 60fps | 4K 60fps | CPU Usage | GPU Usage |
|---------|-------------|----------|-----------|-----------|
| NVENC H.264 | ✅ Smooth | ✅ Smooth | <5% | 10-20% |
| NVENC HEVC | ✅ Smooth | ✅ Smooth | <5% | 10-25% |
| NVENC AV1 | ✅ Smooth | ✅ Smooth | <5% | 15-30% |
| AMF H.264 | ✅ Smooth | ✅ Smooth | <5% | 15-25% |
| AMF HEVC | ✅ Smooth | ✅ Smooth | <5% | 15-30% |
| QSV H.264 | ✅ Smooth | ⚠️ May lag | <5% | iGPU |
| QSV HEVC | ✅ Smooth | ✅ Smooth | <5% | iGPU |
| x264 | ⚠️ May lag | ❌ Not recommended | 60-100% | 0% |

### Encoder Recommendations

| GPU Type | 1080p | 4K | Best Choice |
|----------|-------|-----|-------------|
| NVIDIA RTX 40 | NVENC H.264 | NVENC AV1 | ⭐ AV1 |
| NVIDIA RTX 30/20 | NVENC H.264 | NVENC HEVC | HEVC |
| NVIDIA GTX | NVENC H.264 | NVENC HEVC | HEVC |
| AMD RX 7000 | AMF H.264 | AMF AV1 | ⭐ AV1 |
| AMD RX 6000/5000 | AMF H.264 | AMF HEVC | HEVC |
| Intel Arc | QSV H.264 | QSV AV1 | ⭐ AV1 |
| Intel iGPU | QSV H.264 | QSV HEVC | HEVC |
| Apple Silicon | VT H.264 | VT HEVC | HEVC |
| No dGPU | x264 | ❌ | Reduce resolution |

## Post-Production

Restore transparency in editing software. The steps are the same for both layouts; only the sequence size and layer positions differ.

> **Identify the layout first**: open the recorded file. If the color image is in the top half, it is **top-bottom** (landscape/square source); if it is in the left half, it is **side-by-side** (portrait source). In the Alpha grayscale, white=opaque, black=transparent.
>
> | Layout | Example source | File size | RGB color | Alpha grayscale |
> |--------|----------------|-----------|-----------|-----------------|
> | Top-bottom | 3840×2160 | 3840×4320 | Top half | Bottom half |
> | Side-by-side | 1080×1920 | 2160×1920 | Left half | Right half |

The examples below use landscape 4K (3840×2160) and portrait 1080×1920. For other resolutions, see the reference table at the end.

### Premiere Pro

1. **Create Sequence**: Resolution = original source size, not the recorded file size
   - Top-bottom: 3840×2160 (not 3840×4320)
   - Side-by-side: 1080×1920 (not 2160×1920)
2. **Import footage twice**: Drag to timeline, unlink audio keeping only one track
   ```
   V2: alpha_pack.mp4  ← Alpha grayscale layer (matte)
   V1: alpha_pack.mp4  ← RGB color layer (content)
   ```
3. **Adjust V2 Position**: Effect Controls → Motion → Position
   - Top-bottom: `1920.0, 0.0`
   - Side-by-side: `0.0, 960.0`
4. **Adjust V1 Position**: Effect Controls → Motion → Position
   - Top-bottom: `1920.0, 2160.0`
   - Side-by-side: `1080.0, 960.0`
5. **Apply Track Matte**: Add "Track Matte Key" effect to **V1 (content layer)**
   - Matte: Select **Video 2** (Alpha layer)
   - Composite Using: **Matte Luma**

### After Effects

1. **Create Composition**: Resolution = original source size
   - Top-bottom: 3840×2160
   - Side-by-side: 1080×1920
2. **Add footage twice**:
   ```
   Layer 1: alpha_pack  ← Alpha grayscale layer (matte, on top)
   Layer 2: alpha_pack  ← RGB color layer (content, below)
   ```
3. **Layer 1 Position**:
   - Top-bottom: `1920, 0`
   - Side-by-side: `0, 960`
4. **Layer 2 Position**:
   - Top-bottom: `1920, 2160`
   - Side-by-side: `1080, 960`
5. **Enable Track Matte column**: Right-click layer name → Columns → Modes
6. **Set Matte**: Layer 2's track matte select **"Luma Matte 'Layer 1'"**
   - Layer 1 will auto-hide; if not, manually hide it

#### Fix Black Edges: Pre-compose Method (Recommended)

> ⚠️ **Important**: AE and PR have different default Alpha handling modes. Without this step, semi-transparent edges will have black fringing. Required for both layouts.

After completing the track matte setup:

1. **Pre-compose**: Select both layers (RGB and Alpha matte), right-click → **"Pre-compose"**
   - Check **"Move all attributes into the new composition"**
   - Name it something like "Transparent Character"
2. **Apply Effect**: Select the pre-comp layer, search and add **"Remove Color Matting"** effect
   - Location: Effect → Channel → Remove Color Matting
   - This effect uses the Alpha channel to reverse-calculate and remove the premultiplied black background
3. **Done**: Black edges disappear immediately

### Position Reference

Positions are the same in PR and AE. Let the original source size be W×H (create the sequence/composition at W×H):

| Layout | Alpha Matte Layer Position | RGB Content Layer Position |
|--------|---------------------------|---------------------------|
| Top-bottom (landscape/square) | (W/2, 0) | (W/2, H) |
| Side-by-side (portrait) | (0, H/2) | (W, H/2) |

Common resolutions:

| Source | Layout | File size | Alpha matte layer | RGB content layer |
|--------|--------|-----------|-------------------|-------------------|
| 3840×2160 | Top-bottom | 3840×4320 | (1920, 0) | (1920, 2160) |
| 1920×1080 | Top-bottom | 1920×2160 | (960, 0) | (960, 1080) |
| 2160×3840 | Side-by-side | 4320×3840 | (0, 1920) | (2160, 1920) |
| 1080×1920 | Side-by-side | 2160×1920 | (0, 960) | (1080, 960) |

## Filter Mode (Optional)

Besides the Dock panel, you can use filter mode with other recording plugins:

1. Add **Source Clone** → Select transparent source
2. Right-click Source Clone → Filters → Add **Alpha Channel Packer**
3. Use **Source Record** or similar plugins to record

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

### Build Installer

**Windows** (requires [Inno Setup 6](https://jrsoftware.org/isdl.php)):
```powershell
cd installer
.\build-installer.ps1
```

**macOS** (requires Xcode Command Line Tools):
```bash
cd installer/macos
./build-installer.sh
```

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

## Acknowledgments

- [OBS Studio](https://obsproject.com/)
- [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin)
- [Inno Setup](https://jrsoftware.org/isinfo.php)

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
