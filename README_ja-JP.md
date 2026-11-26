# Sunflowerfa - OBS Alpha Packer

**[🇺🇸 English](README.md)** | **[🇨🇳 中文](README_zh-CN.md)** | 🇯🇵 **日本語**

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-blue)](https://github.com/sunflowerfa/alphaPacker/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-orange)](LICENSE)

> 🎬 **H.264/HEVCで透明動画を録画** — 小さいファイルサイズ、GPUアクセラレーション、完璧なAlphaチャンネル保持

RGBA フレームを「RGB + Alpha」構造にパッキングし、標準エンコーダーで録画。後処理でトラックマットを使用して透明度を復元します。

| 比較 | ProRes 4444 | グリーンスクリーン | Sunflowerfa Alpha Packer |
|------|-------------|-------------------|--------------------------|
| 1分 4K ファイル | ~15 GB | ~300 MB | **~200 MB** |
| ハードウェア加速 | ⚠️ macOSのみ | ✅ | **✅** |
| Alpha品質 | 完璧 | エッジ劣化 | **完璧** |
| 半透明対応 | ✅ | ❌ | **✅** |

**作者**: 葵花fa (sunflowerfa) | **対応OS**: Windows / macOS

## 機能

- ✅ 標準エンコーダーで透明動画を録画（ProRes/MOV不要）
- ✅ ハードウェアアクセラレーション対応（NVENC/QSV/AMF/VideoToolbox）
- ✅ 解像度制限の自動検出とスマート処理
- ✅ 内蔵Dockコントロールパネルで簡単操作
- ✅ 多言語対応（英語、中国語、日本語）
- ✅ Windows / macOSインストーラーでワンクリックインストール/アンインストール

## 典型的なユースケース：VTuber録画

VTuberが本プラグインを使用して透明アバター素材を録画する典型的なワークフローです：

### ワークフロー図

```mermaid
flowchart LR
    A[" VTuberソフト<br/>(透明背景出力)<br/>───────────<br/>VTube Studio<br/>VSeeFace<br/>Live2D Cubism "] -->|" Spout/NDI<br/>透明配信 "| B[" OBS Studio<br/>(Spout2キャプチャ)<br/>───────────<br/>Spoutソースを<br/>ターゲットに選択 "]
    B -->|" Alpha Packer<br/>パッキング録画 "| C[" 透明動画ファイル<br/>(MP4)<br/>───────────<br/>編集ソフトで<br/>透明チャンネル復元 "]
```

### 手順詳細

#### 1. VTuberソフトの設定

VTuberソフトで **Spout出力**（透明背景）を有効にします：

| ソフトウェア | 設定場所 |
|--------------|----------|
| **VTube Studio** | 設定 → 出力 → Spout2を有効化 |
| **VSeeFace** | 設定 → Spout出力を有効化 |
| **Live2D Cubism** | 出力設定 → Spout |
| **VMagicMirror** | 設定 → Spout出力 |

> **ヒント**：背景がグリーンスクリーンや単色ではなく、透明に設定されていることを確認してください。

#### 2. Spout出力解像度のアップグレード（オプション）

VTube StudioのデフォルトSpout出力解像度は比較的低いです。[VTS_HDSpout](https://github.com/xiaoye97/VTS_HDSpout) プラグインを使用して出力解像度を4Kにアップグレードできます：

1. VTS_HDSpoutプラグインをダウンロードしてインストール（[インストールチュートリアル](https://www.bilibili.com/video/BV1Bg4y177Jg)）
2. VTube Studioでプラグインを有効化
3. Spout出力解像度を3840×2160に設定

> **ヒント**：Spout出力解像度が高いほど、録画素材がより鮮明になります。ハードウェア性能が許す場合は4K出力を推奨します。

#### 3. OBSにSpoutソースを追加

1. [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin) をインストール
2. OBSでソース追加 → **Spout2 Capture**
3. VTuberソフトのSpout出力を選択

#### 4. Alpha Packerで録画

1. Dockパネルを開く（表示 → ドック → Alpha Packer）
2. **ターゲットソース**：追加したSpout2 Captureソースを選択
3. エンコーダーとビットレートを設定
4. **録画開始** をクリック

#### 5. ポストプロダクション

録画完了後、編集ソフトで **トラックマット** を使用して透明チャンネルを復元します（下記「後処理」セクション参照）。

### 活用シーン

| シーン | 説明 |
|--------|------|
| **動画編集** | ゲーム実況や解説動画に透明アバターを重ねる |
| **配信切り抜き** | 切り抜き動画にアバター素材を追加 |
| **ショート動画** | TikTok/YouTube Shorts向けの縦型コンテンツ制作 |
| **コラボ企画** | 他のクリエイター向けに透明素材を書き出し |
| **スタンプ/絵文字** | 特定のアクションを録画してアニメーションスタンプ作成 |

### macOSユーザー向け

macOSでは、Spoutの代わりに **NDI** または **Syphon** を使用できます：

| プロトコル | OBSプラグイン | 説明 |
|------------|---------------|------|
| NDI | [obs-ndi](https://github.com/obs-ndi/obs-ndi) | クロスデバイスネットワーク配信 |
| Syphon | [obs-syphon](https://github.com/zakk4223/obs-syphon) | macOSネイティブ共有 |

## インストール

### Windows（インストーラー推奨）

[Releases](https://github.com/sunflowerfa/alphaPacker/releases) からダウンロード：

| ファイル | 説明 |
|----------|------|
| `OBS-Alpha-Packer-Setup-x.x.x.exe` | **インストーラー（推奨）** |
| `obs-alpha-packer-windows-x64.zip` | ポータブル ZIP |

**インストーラーの特徴**：
- OBSインストールディレクトリを自動検出
- 多言語インターフェース
- アンインストーラーを自動作成

**アンインストール**：Windows設定 → アプリ → "OBS Alpha Packer" を検索 → アンインストール

### macOS（インストーラー推奨）

[Releases](https://github.com/sunflowerfa/alphaPacker/releases) からダウンロード：

| ファイル | 説明 |
|----------|------|
| `OBS-Alpha-Packer-x.x.x.pkg` | **インストーラー（推奨）** |
| `obs-alpha-packer-macos.zip` | ポータブル ZIP |

**インストーラーの特徴**：
- `.pkg` をダブルクリックでインストール
- 多言語インターフェース
- OBSが実行中かどうかを自動検出
- アンインストールスクリプト付き

**アンインストール**：`uninstall.command` スクリプトをダブルクリック、または手動で削除：
```
rm -rf ~/Library/Application\ Support/obs-studio/plugins/obs-alpha-packer.plugin
```

**手動インストール（ポータブル）**：ZIPを解凍して `.plugin` ファイルを以下にコピー：
```
~/Library/Application Support/obs-studio/plugins/
```

## 動作原理

```mermaid
flowchart LR
    subgraph Original [" 元画像 (1920×1080) "]
        A[" RGBAフレーム "]
    end
    Original -->|" パック "| Packed
    subgraph Packed [" パック後 (1920×2160) "]
        direction TB
        B1[" RGBカラー<br/>(上半分) "]
        B2[" Alphaグレー<br/>(下半分) "]
        B1 --- B2
    end
```

Alphaチャンネルはグレースケール画像として保存されます（白=不透明、黒=透明）。後処理でトラックマットを使用して透明度を復元します。

パッキング方向はソースの形状から自動で選ばれ、常に短辺方向に並べます：

| ソース形状 | レイアウト | 例 |
|------------|------------|----|
| 横長 / 正方形（幅 ≥ 高さ） | 上下：上 RGB、下 Alpha | 1920×1080 → 1920×2160 |
| 縦長（高さ > 幅） | 左右：左 RGB、右 Alpha | 1080×1920 → 2160×1920 |

縦長ソースを上下に並べると 1080×3840 のような縦長フレームになり、多くのハードウェアデコーダー（スマホ、ブラウザ、一部の編集ソフト）で再生できません。左右に並べれば両辺とも 2160 以下に収まります。

## クイックスタート

### 1. Dockパネルを開く

メニュー → **ドック** → **Alpha Packerコントロールパネル**

### 2. 録画設定

| 設定 | 説明 |
|------|------|
| **ターゲットソース** | 録画する透明ソースを選択（例：Spout、ブラウザソース） |
| **出力ディレクトリ** | ファイル保存場所 |
| **エンコーダー** | 推奨：NVENC HEVC または x264 |
| **レート制御** | 推奨：CBR |
| **ビットレート** | デフォルト 20,000 Kbps、解像度に応じて調整（下表参照） |

### 3. 録画開始

**録画開始** をクリック → 完了したら **録画停止** をクリック

## 解像度対応

### 自動処理

プラグインは解像度制限を自動検出して処理します：

| ソース解像度 | パッキング後 | 処理方法 |
|--------------|--------------|----------|
| 1080p (1920×1080) | 1920×2160 | ✅ 直接録画 |
| 4K (3840×2160) | 3840×4320 | ✅ 直接録画 |
| 8K (7680×4320) | 7680×8640 | ⚠️ 自動スケーリング |

### 8Kソース処理

パッキング後の8K高さがNVENC制限（8192）を超える場合：

1. **自動フォールバック**：x264 → NVENC HEVC/AV1
2. **自動スケーリング**：8192以内に等比率スケール（約5%の解像度損失）
3. **完全なフレーム**：クロップなし、完全なコンテンツを保持

```
8Kソース処理フロー：
7680×4320 → パック → 7680×8640 → 自動スケール → 7280×8192 → NVENC HEVC録画
```

## 推奨設定

**デフォルトビットレート：20,000 Kbps (20 Mbps)**、ほとんどの場面で十分です。

| ソース解像度 | パッキング後解像度 | 推奨ビットレート (CBR) | 推定ファイルサイズ (1分あたり) |
|--------------|-------------------|----------------------|------------------------------|
| 720p (1280×720) | 1280×1440 | 8,000 - 12,000 Kbps | ~60 - 90 MB |
| 1080p (1920×1080) | 1920×2160 | 15,000 - 20,000 Kbps | ~110 - 150 MB |
| 2K (2560×1440) | 2560×2880 | 20,000 - 25,000 Kbps | ~150 - 190 MB |
| 4K (3840×2160) | 3840×4320 | 20,000 - 30,000 Kbps | ~150 - 225 MB |

> **ヒント**：パッキング後の下半分はグレースケールAlphaマップで、カラー部分より情報量が少ないです。ビットレート不足の場合、Alphaエッジにブロックノイズが発生する可能性があります。

| 用途 | エンコーダー | レート制御 | ビットレート | 備考 |
|------|--------------|------------|-------------|------|
| **推奨** | NVENC HEVC | CBR | 20,000 Kbps | ハードウェア加速、HEVCは圧縮効率が高い |
| **互換性** | x264 | CBR | 20,000 Kbps | ソフトウェアエンコード、CPU使用率高、互換性最高 |
| **小ファイル** | NVENC H.264 | CBR | 10,000 - 15,000 Kbps | ファイルサイズ小、シンプルなシーン向け |

## 対応エンコーダー

### NVIDIA (NVENC)

| エンコーダーID | 表示名 | 形式 | 動作要件 | 性能 | 品質 | 備考 |
|----------------|--------|------|----------|------|------|------|
| `obs_nvenc_h264_tex` | [HW] NVIDIA NVENC H.264 | H.264 | GTX 600+ | ★★★★★ | ★★★ | 最高互換性 |
| `jim_nvenc` | [HW] NVIDIA NVENC H.264 (Legacy) | H.264 | GTX 600+ | ★★★★★ | ★★★ | レガシーNVENC |
| `obs_nvenc_hevc_tex` | [HW] NVIDIA NVENC HEVC | HEVC | GTX 900+ | ★★★★★ | ★★★★ | 高解像度推奨 |
| `obs_nvenc_av1_tex` | [HW] NVIDIA NVENC AV1 | AV1 | RTX 4000+ | ★★★★★ | ★★★★★ | 最高品質 |

**プラグイン設定**：4K+: `preset=p1, tune=ull` | 低解像度: `preset=p4, tune=ll`

### AMD (AMF)

| エンコーダーID | 表示名 | 形式 | 動作要件 | 性能 | 品質 | 備考 |
|----------------|--------|------|----------|------|------|------|
| `h264_texture_amf` | [HW] AMD HW H.264 (AVC) | H.264 | RX 400+ | ★★★★ | ★★★ | VCNエンコード |
| `h265_texture_amf` | [HW] AMD HW H.265 (HEVC) | HEVC | RX 400+ | ★★★★ | ★★★★ | 高解像度推奨 |
| `av1_texture_amf` | [HW] AMD HW AV1 | AV1 | RX 7000+ | ★★★★★ | ★★★★★ | VCN 4.0 |

**プラグイン設定**：4K+: `preset=speed, usage=ultralowlatency` | 低解像度: `preset=balanced, usage=lowlatency`

### Intel (QSV)

| エンコーダーID | 表示名 | 形式 | 動作要件 | 性能 | 品質 | 備考 |
|----------------|--------|------|----------|------|------|------|
| `obs_qsv11` | [HW] QuickSync H.264 | H.264 | 第6世代+ 内蔵GPU | ★★★★ | ★★★ | 最も一般的 |
| `obs_qsv11_hevc` | [HW] QuickSync HEVC | HEVC | 第6世代+ 内蔵GPU | ★★★★ | ★★★★ | 高解像度推奨 |
| `obs_qsv11_av1` | [HW] QuickSync AV1 | AV1 | Arc 独立GPU | ★★★★★ | ★★★★★ | Arc専用 |

**プラグイン設定**：4K+: `target_usage=7, lookahead=false` | 低解像度: `target_usage=4`

### Apple (VideoToolbox)

| エンコーダーID | 表示名 | 形式 | 動作要件 | 性能 | 品質 | 備考 |
|----------------|--------|------|----------|------|------|------|
| `com.apple.videotoolbox.videoencoder.ave.avc` | [HW] Apple VT H264 Hardware Encoder | H.264 | Apple Silicon/Intel Mac | ★★★★ | ★★★ | 最大高さ2304 |
| `com.apple.videotoolbox.videoencoder.ave.hevc` | [HW] Apple VT HEVC Hardware Encoder | HEVC | Apple Silicon/Intel Mac | ★★★★★ | ★★★★ | 推奨 |
| `com.apple.videotoolbox.videoencoder.prores` | [HW] Apple VT ProRes Hardware Encoder | ProRes | Apple Silicon | ★★★★★ | ★★★★★ | 最高品質 |

### ソフトウェア (CPU)

| エンコーダーID | 表示名 | 形式 | 動作要件 | 性能 | 品質 | 備考 |
|----------------|--------|------|----------|------|------|------|
| `obs_x264` | [SW] x264 | H.264 | 任意のCPU | ★★ | ★★★★ | 汎用フォールバック |

**プラグイン設定**：4K+: `preset=ultrafast, tune=zerolatency` | 2K-4K: `preset=superfast` | 低解像度: `preset=veryfast`

### 性能比較

| エンコーダー | 1080p 60fps | 4K 60fps | CPU使用率 | GPU使用率 |
|--------------|-------------|----------|-----------|-----------|
| NVENC H.264 | ✅ スムーズ | ✅ スムーズ | <5% | 10-20% |
| NVENC HEVC | ✅ スムーズ | ✅ スムーズ | <5% | 10-25% |
| NVENC AV1 | ✅ スムーズ | ✅ スムーズ | <5% | 15-30% |
| AMF H.264 | ✅ スムーズ | ✅ スムーズ | <5% | 15-25% |
| AMF HEVC | ✅ スムーズ | ✅ スムーズ | <5% | 15-30% |
| QSV H.264 | ✅ スムーズ | ⚠️ ラグの可能性 | <5% | 内蔵GPU |
| QSV HEVC | ✅ スムーズ | ✅ スムーズ | <5% | 内蔵GPU |
| x264 | ⚠️ ラグの可能性 | ❌ 非推奨 | 60-100% | 0% |

### エンコーダー推奨

| GPU タイプ | 1080p | 4K | 最適選択 |
|------------|-------|-----|----------|
| NVIDIA RTX 40 | NVENC H.264 | NVENC AV1 | ⭐ AV1 |
| NVIDIA RTX 30/20 | NVENC H.264 | NVENC HEVC | HEVC |
| NVIDIA GTX | NVENC H.264 | NVENC HEVC | HEVC |
| AMD RX 7000 | AMF H.264 | AMF AV1 | ⭐ AV1 |
| AMD RX 6000/5000 | AMF H.264 | AMF HEVC | HEVC |
| Intel Arc | QSV H.264 | QSV AV1 | ⭐ AV1 |
| Intel 内蔵GPU | QSV H.264 | QSV HEVC | HEVC |
| Apple Silicon | VT H.264 | VT HEVC | HEVC |
| 独立GPUなし | x264 | ❌ | 解像度を下げる |

## 後処理

編集ソフトで透明度を復元します。手順は両レイアウトとも同じで、シーケンスサイズとレイヤー位置だけが異なります。

> **まずレイアウトを確認**：録画ファイルを開き、カラー画像が上半分にあれば**上下配置**（横長/正方形ソース）、左半分にあれば**左右配置**（縦長ソース）です。Alphaグレースケールは白=不透明、黒=透明。
>
> | レイアウト | ソース例 | ファイルサイズ | RGBカラー | Alphaグレースケール |
> |------------|----------|----------------|-----------|---------------------|
> | 上下配置 | 3840×2160 | 3840×4320 | 上半分 | 下半分 |
> | 左右配置 | 1080×1920 | 2160×1920 | 左半分 | 右半分 |

以下は横長4K（3840×2160）と縦長1080×1920の例です。他の解像度は末尾のリファレンス表を参照してください。

### Premiere Pro

1. **シーケンス作成**：解像度 = ソースの元のサイズ（録画ファイルのサイズではない）
   - 上下配置：3840×2160（3840×4320ではない）
   - 左右配置：1080×1920（2160×1920ではない）
2. **素材を2回インポート**：タイムラインにドラッグ、オーディオをアンリンクして1トラックのみ保持
   ```
   V2: alpha_pack.mp4  ← Alphaグレースケールレイヤー（マット）
   V1: alpha_pack.mp4  ← RGBカラーレイヤー（コンテンツ）
   ```
3. **V2の位置調整**：エフェクトコントロール → モーション → 位置
   - 上下配置：`1920.0, 0.0`
   - 左右配置：`0.0, 960.0`
4. **V1の位置調整**：エフェクトコントロール → モーション → 位置
   - 上下配置：`1920.0, 2160.0`
   - 左右配置：`1080.0, 960.0`
5. **トラックマット適用**：**V1（コンテンツレイヤー）** に「トラックマットキー」エフェクトを追加
   - マット：**ビデオ2**（Alphaレイヤー）を選択
   - 合成方法：**マット輝度**

### After Effects

1. **コンポジション作成**：解像度 = ソースの元のサイズ
   - 上下配置：3840×2160
   - 左右配置：1080×1920
2. **素材を2回追加**：
   ```
   レイヤー1: alpha_pack  ← Alphaグレースケールレイヤー（マット、上）
   レイヤー2: alpha_pack  ← RGBカラーレイヤー（コンテンツ、下）
   ```
3. **レイヤー1の位置**：
   - 上下配置：`1920, 0`
   - 左右配置：`0, 960`
4. **レイヤー2の位置**：
   - 上下配置：`1920, 2160`
   - 左右配置：`1080, 960`
5. **トラックマット列を有効化**：レイヤー名を右クリック → 列 → モード
6. **マット設定**：レイヤー2のトラックマットで **「ルミナンスマット "レイヤー1"」** を選択
   - レイヤー1は自動的に非表示になります。非表示にならない場合は手動で目のアイコンをオフにしてください

#### 黒エッジ修正：プリコンポーズ法（推奨）

> ⚠️ **重要**：AEとPRはデフォルトのAlpha処理モードが異なります。この手順なしでは、半透明エッジに黒フリンジが発生します。両レイアウトとも必要です。

トラックマット設定完了後：

1. **プリコンポーズ**：両方のレイヤー（RGBレイヤーとAlphaマット）を選択、右クリック → **「プリコンポーズ」**
   - **「すべての属性を新規コンポジションに移動」** をチェック
   - 「透明キャラクター」などと名前を付ける
2. **エフェクト適用**：プリコンプレイヤーを選択、**「カラーマット削除」** エフェクトを検索して追加
   - 場所：エフェクト → チャンネル → カラーマット削除
   - このエフェクトはAlphaチャンネルを使用してプリマルチプライされた黒背景を逆算して削除します
3. **完了**：黒エッジがすぐに消えます

### 位置リファレンス

PR と AE の位置値は同じです。ソースの元のサイズを W×H とします（シーケンス/コンポジションも W×H で作成）：

| レイアウト | Alphaマットレイヤー位置 | RGBコンテンツレイヤー位置 |
|------------|-------------------------|---------------------------|
| 上下配置（横長/正方形） | (W/2, 0) | (W/2, H) |
| 左右配置（縦長） | (0, H/2) | (W, H/2) |

よく使う解像度：

| ソース | レイアウト | ファイルサイズ | Alphaマットレイヤー | RGBコンテンツレイヤー |
|--------|------------|----------------|---------------------|-----------------------|
| 3840×2160 | 上下配置 | 3840×4320 | (1920, 0) | (1920, 2160) |
| 1920×1080 | 上下配置 | 1920×2160 | (960, 0) | (960, 1080) |
| 2160×3840 | 左右配置 | 4320×3840 | (0, 1920) | (2160, 1920) |
| 1080×1920 | 左右配置 | 2160×1920 | (0, 960) | (1080, 960) |

## フィルターモード（オプション）

Dockパネル以外に、他の録画プラグインと組み合わせてフィルターモードを使用できます：

1. **ソースクローン** を追加 → 透明ソースを選択
2. ソースクローンを右クリック → フィルター → **Alphaチャンネルパッカー** を追加
3. **Source Record** などのプラグインで録画

## ビルド

### 依存関係

- CMake 3.16+
- OBS Studio（インストール済み）
- Qt6（オプション、Dockパネル用）
- **Windows**: Visual Studio 2019/2022
- **macOS**: Xcode Command Line Tools

### ビルドコマンド

**Windows**（インストールには管理者権限が必要）：
```powershell
.\build.ps1             # ビルドのみ
.\build.ps1 -Install    # ビルドして C:\ProgramData\obs-studio\plugins\ にインストール
```

**macOS**：
```bash
./build.sh              # ビルドのみ
./build.sh install      # ビルドしてインストール
```

### インストーラービルド

**Windows**（[Inno Setup 6](https://jrsoftware.org/isdl.php) が必要）：
```powershell
cd installer
.\build-installer.ps1
```

**macOS**（Xcode Command Line Toolsが必要）：
```bash
cd installer/macos
./build-installer.sh
```

## インストールパス

### Windows（インストーラー & build.ps1）

OBS推奨のシステムレベルプラグインディレクトリにインストール：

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

**Q: プレビューが黒い？**
A: ターゲットソースが選択されており、コンテンツを出力しているか確認してください。

**Q: 録画ファイルはどこ？**
A: 出力ディレクトリ内、ファイル名：`alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: 8K録画が失敗する？**
A: 8Kパッキングがエンコーダー制限を超えています。プラグインは自動スケール（約5%解像度損失）します。それでも失敗する場合はソース解像度を下げてください。

**Q: エンコーダーエラー？**
A: プラグインは自動検出して互換性のあるエンコーダーにフォールバックします。x264が失敗するとNVENC HEVCを試みます。

**Q: アンインストール方法は？**
A: Windows設定 → アプリ → "OBS Alpha Packer" を検索 → アンインストール

**Q: どの透明ソースがサポートされている？**
A: Spout、NDI、ブラウザソース、PNG画像、Alpha動画、一部のゲームキャプチャなど。

## 貢献

貢献を歓迎します！

### 問題の報告

- [Issues](https://github.com/sunflowerfa/alphaPacker/issues) でバグ報告や機能リクエストを提出
- OBSバージョン、OS、プラグインバージョンを含めてください
- エラーがある場合はOBSログを添付（ヘルプ → ログファイル → 現在のログを表示）

### コードの提出

1. このリポジトリを **Fork**
2. 機能ブランチを作成：`git checkout -b feature/your-feature`
3. 変更をコミット：`git commit -m "Add: 機能説明"`
4. ブランチをプッシュ：`git push origin feature/your-feature`
5. **Pull Request** を作成

### コードスタイル

- C/C++ は **タブインデント** を使用、OBSスタイルの `snake_case` 命名に従う
- コミットメッセージは命令形：`Fix dock init crash`、`Add HEVC encoder support`
- PRには含める：変更説明、テスト方法、スクリーンショット（UI変更の場合）

### ローカライゼーション

言語サポートの追加を歓迎：

1. `data/locale/en-US.ini` を新しい言語ファイルにコピー（例：`ko-KR.ini`）
2. すべての文字列を翻訳
3. PRを提出

## 謝辞

- [OBS Studio](https://obsproject.com/)
- [OBS Spout2 Plugin](https://github.com/Off-World-Live/obs-spout2-plugin)
- [Inno Setup](https://jrsoftware.org/isinfo.php)

## ライセンス

このプロジェクトは **GNU General Public License v3.0** でライセンスされています。

詳細は [LICENSE](LICENSE) ファイルを参照してください。

```
Copyright (C) 2026 葵花fa (sunflowerfa)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
```
