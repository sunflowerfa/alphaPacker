# OBS Alpha Packer User Guide

🇺🇸 **English** | **[🇨🇳 中文](USAGE_zh-CN.md)** | **[🇯🇵 日本語](USAGE_ja-JP.md)**

## Table of Contents

- [Introduction](#introduction)
- [How It Works](#how-it-works)
- [Installation](#installation)
- [OBS Recording Settings](#obs-recording-settings)
- [Post-Production](#post-production)
  - [Adobe Premiere Pro](#adobe-premiere-pro)
  - [DaVinci Resolve](#davinci-resolve)
  - [Adobe After Effects](#adobe-after-effects)
  - [Final Cut Pro](#final-cut-pro)
- [Recommended Settings](#recommended-settings)
- [FAQ](#faq)
- [Technical Specifications](#technical-specifications)

---

## Introduction

**OBS Alpha Packer** is an OBS Studio plugin for recording video content with transparency (such as VTuber avatars, green screen keyed footage, etc.).

### Why This Plugin?

Standard video encoders (H.264, HEVC) don't support Alpha channels. Traditional solutions require ProRes 4444 or VP9 encoders, but these have issues:

| Encoder | Problem |
|---------|---------|
| ProRes 4444 | Huge file size, poor Windows compatibility |
| VP9 | Slow encoding, limited hardware acceleration |
| PNG Sequence | Too many files, difficult to manage |

**Alpha Packer's Solution**: Pack the Alpha channel into the bottom half of the frame, encode with standard H.264/HEVC, restore transparency in post using track mattes.

---

## How It Works

```
┌─────────────────────────────────────────────────────────────────┐
│                     Recording Phase (OBS)                        │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   Original Source (1920×1080)      Packed Output (1920×2160)    │
│   ┌─────────────────┐             ┌─────────────────┐           │
│   │    ┌─────┐      │             │   RGB Color     │ ← Top     │
│   │    │VTuber│     │      →      │   (Full Image)  │           │
│   │    │Avatar│     │             ├─────────────────┤           │
│   │    └─────┘      │             │   Alpha Gray    │ ← Bottom  │
│   │ (Transparent BG) │             │ (White=Opaque)  │           │
│   └─────────────────┘             └─────────────────┘           │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                  Post-Production (Editing Software)              │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   V2 (Content Layer)              Final Result                  │
│   ┌─────────────────┐             ┌─────────────────┐           │
│   │   RGB Color     │             │    ┌─────┐      │           │
│   │  (Crop Bottom)  │      →      │    │VTuber│     │           │
│   └─────────────────┘             │    │Avatar│     │           │
│           ↑                       │    └─────┘      │           │
│     Track Matte (Luma)            │ (Transparent BG) │           │
│           ↓                       └─────────────────┘           │
│   V1 (Matte Layer)                                              │
│   ┌─────────────────┐                                           │
│   │   Alpha Gray    │                                           │
│   │   (Crop Top)    │                                           │
│   └─────────────────┘                                           │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## Installation

### Option 1: Build from Source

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

### Option 2: Manual Install

After downloading pre-built package:

**macOS**: Copy `obs-alpha-packer.plugin` to:
```
~/Library/Application Support/obs-studio/plugins/
```

**Windows**: Copy folder to:
```
%APPDATA%\obs-studio\plugins\obs-alpha-packer\
```

**Restart OBS** after installation.

---

## OBS Recording Settings

### Option 1: Alpha Packer Recorder Source (Recommended)

The simplest method, no third-party plugins required.

#### Step 1: Add Source

1. In OBS "Sources" panel, click `+`
2. Select **Alpha Packer Recorder**

#### Step 2: Configure Settings

| Setting | Description | Recommended |
|---------|-------------|-------------|
| **Target Source** | Select transparent source to record | Your VTuber source, browser source, etc. |
| **Output Directory** | Recording file save location | Location with sufficient disk space |
| **Encoder** | Video encoder | x264 or hardware encoder |
| **Rate Control** | Quality control method | CQP (Recommended) |
| **CQP Value** | Quality parameter | 15-20 (lower = higher quality) |

#### Step 3: Start Recording

1. Confirm preview shows correctly (top half color, bottom half grayscale)
2. Click **Start Recording**
3. Perform your streaming/recording activity
4. Click **Stop Recording** when done

#### Output File

Recording files saved in output directory, filename format:
```
alpha_pack_YYYYMMDD_HHMMSS.mp4
```

### Option 2: Filter Mode

For users with Source Record plugin.

1. Add "Source Clone" → Select target transparent source
2. Right-click Source Clone → Filters → Add **Alpha Channel Packer (Filter)**
3. Add **Source Record** filter for recording

---

## Post-Production

> **Core Principle**: Alpha Pack video height is 2× original (e.g., 1920×2160). Top half is RGB color, bottom half is Alpha grayscale. Post-production requires adjusting positions so two layers show top/bottom halves respectively, then compositing with track matte.

### Adobe Premiere Pro

#### Method 1: Position Adjustment (Recommended, Simplest)

> Assuming original resolution 1920×1080, Alpha Pack video is 1920×2160

**Step 1: Create Sequence**
- File → New → Sequence
- Resolution: **1920×1080** (original size, not 2160!)
- Frame rate: Match recording

**Step 2: Place Footage**
- Drag Alpha Pack video to timeline
- Alt+drag to duplicate
- Ensure both clips aligned:
  ```
  V2: alpha_pack_video.mp4  ← Content layer (top)
  V1: alpha_pack_video.mp4  ← Matte layer (bottom)
  ```

**Step 3: Adjust Content Layer Position (V2)**
- Select V2 track clip
- Effect Controls → Motion → **Position**
- Change Y value to **1080** (equals sequence height)
- Position: `960, 1080`
- Now shows video's **top half (RGB color)**

**Step 4: Adjust Matte Layer Position (V1)**
- Select V1 track clip
- Effect Controls → Motion → **Position**
- Change Y value to **0**
- Position: `960, 0`
- Now shows video's **bottom half (Alpha grayscale)**

**Step 5: Apply Track Matte Key**
- Select **V2** track clip
- Effect → Video Effects → Keying → **Track Matte Key**
- In Effect Controls set:
  - **Matte**: Video 1
  - **Composite Using**: Matte Luma

**Done!** V2 content now shows transparency based on V1 luminance (white=opaque, black=transparent).

#### Position Value Quick Reference

| Sequence Height | V2 (Content) Position Y | V1 (Matte) Position Y |
|-----------------|-------------------------|------------------------|
| 1080 | 1080 | 0 |
| 720 | 720 | 0 |
| 1440 | 1440 | 0 |
| 2160 | 2160 | 0 |

> **Pattern**: V2 Y = sequence height, V1 Y = 0

---

### DaVinci Resolve

#### Method 1: Position Adjustment (Recommended)

**Step 1: Create Timeline**
- Right-click Media Pool → Timeline → Create New Timeline
- Use custom settings: **1920×1080** (original size)

**Step 2: Place Footage**
```
Video Track 2: alpha_pack_video  ← Content layer
Video Track 1: alpha_pack_video  ← Matte layer (Alt+drag to duplicate)
```

**Step 3: Adjust Content Layer (Track 2)**
- Select Track 2 clip
- Inspector → Transform → **Position Y**
- Set to **-540** (move up half sequence height)

**Step 4: Adjust Matte Layer (Track 1)**
- Select Track 1 clip
- Inspector → Transform → **Position Y**
- Set to **540** (move down half sequence height)

**Step 5: Set Matte**
- Select Track 2 clip
- Inspector → Composite → Check **Use Track Matte**
- Ensure matte type is Luma

---

### Adobe After Effects

#### Method 1: Position Adjustment (Recommended)

**Step 1: Create Composition**
- Composition → New Composition
- Resolution: **1920×1080** (original size)

**Step 2: Add Footage**
- Drag Alpha Pack video to timeline twice
```
Layer 1: alpha_pack_video  ← Content layer (top)
Layer 2: alpha_pack_video  ← Matte layer (bottom)
```

**Step 3: Adjust Content Layer Position (Layer 1)**
- Select Layer 1
- Press P for Position property
- Set position: `960, 1080` (Y = composition height)
- Shows video's **top half (RGB)**

**Step 4: Adjust Matte Layer Position (Layer 2)**
- Select Layer 2
- Press P for Position property
- Set position: `960, 0` (Y = 0)
- Shows video's **bottom half (Alpha)**

**Step 5: Set Track Matte**
- Ensure timeline shows "Modes" column (F4 to toggle)
- In Layer 1's "Track Matte" dropdown select: **Luma Matte "Layer 2 name"**

#### Fix Black Edges: Pre-compose Method (Recommended)

> ⚠️ **Important**: AE and PR have different default Alpha handling modes. Without this step, semi-transparent edges will have black fringing.

After completing track matte setup:

1. **Pre-compose**: Select both layers (Layer 1 and Layer 2), right-click → **"Pre-compose"**
   - Check **"Move all attributes into the new composition"**
   - Name it "Transparent Character" or similar
2. **Apply Effect**: Select pre-comp layer, search and add **"Remove Color Matting"** effect
   - Location: Effect → Channel → Remove Color Matting
   - This effect uses the Alpha channel to reverse-calculate and remove premultiplied black background, restoring correct semi-transparent colors
3. **Done**: Black edges disappear immediately, export normally

#### Using Expressions (Auto-adapt to any resolution)

Content layer position expression:
```javascript
[thisComp.width/2, thisComp.height]
```

Matte layer position expression:
```javascript
[thisComp.width/2, 0]
```

---

### Final Cut Pro

#### Position Adjustment Method

**Step 1: Create Project**
- File → New → Project
- Resolution: **1920×1080** (original size)

**Step 2: Place Footage**
- Drag Alpha Pack video to timeline
- Option+drag to duplicate
- Top layer is content, bottom layer is matte

**Step 3: Adjust Content Layer (Top)**
- Select top layer clip
- Video Inspector → Transform → **Position Y**
- Set to **-540** (offset up half frame height)

**Step 4: Adjust Matte Layer (Bottom)**
- Select bottom layer clip
- Video Inspector → Transform → **Position Y**
- Set to **540** (offset down half frame height)

**Step 5: Apply Matte**
- Select top layer clip
- Video Inspector → Compositing
- Matte Mode: **Luma Matte**
- Matte Source: Select bottom layer clip

---

## Recommended Settings

### Recording Quality

| Use Case | Encoder | Rate Control | Value | File Size Reference |
|----------|---------|--------------|-------|---------------------|
| **Highest Quality** | x264 | CQP | 15 | ~500MB/min |
| **High Quality** | x264 / HEVC | CQP | 18 | ~200MB/min |
| **Balanced** | H.264 Hardware | CQP | 20 | ~100MB/min |
| **Small File** | H.264 Hardware | CBR | 15 Mbps | ~110MB/min |

### Encoder Selection

| Platform | Recommended Encoder |
|----------|---------------------|
| **macOS (Apple Silicon)** | Apple VT H264/HEVC Hardware |
| **macOS (Intel)** | x264 |
| **Windows (NVIDIA)** | NVENC H.264/HEVC |
| **Windows (AMD)** | AMF H.264/HEVC |
| **Windows (Intel)** | QuickSync H.264/HEVC |
| **Universal** | x264 (best compatibility) |

### Resolution Considerations

Recording resolution doubles (height×2):

| Source Resolution | Output Resolution | Notes |
|-------------------|-------------------|-------|
| 1920×1080 | 1920×2160 | 4K level output |
| 1280×720 | 1280×1440 | Medium quality |
| 2560×1440 | 2560×2880 | High resolution source |

---

## FAQ

### Recording Issues

**Q: Preview is black?**
> A: Check if target source is selected and has content display.

**Q: Where are recording files?**
> A: In the output directory, filename format: `alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: Recording shows only black or white?**
> A: Confirm target source actually has Alpha channel. Regular video sources, display capture, etc. have no transparency.

**Q: What transparent sources are supported?**
> A:
> - Browser source (HTML/CSS transparent background)
> - PNG/GIF images (with Alpha channel)
> - NDI source (with Alpha support)
> - Some game capture (e.g., Unity games with transparent background)
> - VTuber software output (VTube Studio, Live2D, etc.)

### Post-Production Issues

**Q: Black/white edges after track matte?**
> A: Check if crop is exactly 50%, and both layer positions are correctly aligned.

**Q: Alpha channel inverted (transparent where should be opaque)?**
> A: In track matte settings, check "Invert Matte" or "Invert Alpha".

**Q: Image offset?**
> A: After cropping, adjust layer Y position. Content layer moves up, matte layer moves down.

**Q: Transparency lost after export?**
> A: Ensure export format supports Alpha channel:
> - ProRes 4444 (recommended)
> - DNxHR 444
> - Animation (macOS only)
> - PNG Sequence
> - WebM (VP9)

---

## Technical Specifications

### Output Format

| Property | Value |
|----------|-------|
| Container | MP4 |
| Video Encoding | H.264 / HEVC (depending on selection) |
| Audio Encoding | AAC 128kbps |
| Pixel Format | YUV 4:2:0 |
| Color Space | sRGB |

### System Requirements

| Item | Minimum |
|------|---------|
| OBS Studio | 28.0+ |
| macOS | 10.15+ |
| Windows | 10/11 64-bit |
| GPU | OpenGL 4.1+ support |

### Performance Impact

- GPU usage: +5-15% (depends on resolution)
- Memory usage: +50-200MB
- Disk write: Depends on bitrate settings

---

## Appendix: Quick Reference Cards

### OBS Settings Quick Reference

```
1. Sources → + → Alpha Packer Recorder
2. Target Source → [Your transparent source]
3. Output Directory → [Choose location]
4. Encoder → x264 or hardware
5. Rate Control → CQP
6. CQP Value → 18
7. Click "Start Recording"
```

### Premiere Pro Quick Reference (1920×1080 sequence)

```
V2: Video clip, Position Y=1080, Add Track Matte Key (Matte Luma, V1)
V1: Video clip, Position Y=0
```

### DaVinci Resolve Quick Reference

```
Track 2: Video clip, Position Y=-540, Composite→Use Track Matte
Track 1: Video clip, Position Y=540
```

### After Effects Quick Reference (1920×1080 composition)

```
Layer 1: Video clip, Position(960,1080), Track Matte→Luma Matte(Layer 2)
Layer 2: Video clip, Position(960,0)
```

### Universal Position Formula

| Software | Content Layer (Show RGB) | Matte Layer (Show Alpha) |
|----------|--------------------------|--------------------------|
| Premiere Pro | Y = Sequence Height | Y = 0 |
| After Effects | Y = Composition Height | Y = 0 |
| DaVinci Resolve | Y = -Sequence Height/2 | Y = +Sequence Height/2 |
| Final Cut Pro | Y = -Sequence Height/2 | Y = +Sequence Height/2 |

---

*Documentation Version: 1.5.1 | Last Updated: 2026-02*
