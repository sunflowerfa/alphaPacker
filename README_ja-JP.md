# Sunflowerfa - OBS Alpha Packer

**[🇺🇸 English](README.md)** | **[🇨🇳 中文](README_zh-CN.md)** | 🇯🇵 **日本語**

[![Build](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml/badge.svg)](https://github.com/sunflowerfa/alphaPacker/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-blue)](https://github.com/sunflowerfa/alphaPacker/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-orange)](LICENSE)

> H.264/HEVCで透明動画を録画 — 小さいファイルサイズ、GPUアクセラレーション、完璧なAlphaチャンネル保持

RGBA フレームを「RGB + Alpha」構造にパッキングし、標準エンコーダーで録画。後処理でトラックマットを使用して透明度を復元します。

| 比較 | ProRes 4444 | グリーンスクリーン | Sunflowerfa Alpha Packer |
|------|-------------|-------------------|--------------------------|
| 1分 4K ファイル | ~15 GB | ~300 MB | **~400 MB** |
| ハードウェア加速 | macOSのみ | ✅ | **✅** |
| Alpha品質 | 完璧 | エッジ劣化 | **完璧** |
| 半透明対応 | ✅ | ❌ | **✅** |

**作者**: sunflowerfa | **対応OS**: Windows / macOS

## 機能

- 標準エンコーダーで透明動画を録画（ProRes/MOV不要）
- ハードウェアアクセラレーション対応（NVENC/QSV/AMF/VideoToolbox）
- 解像度制限の自動検出とスマート処理
- 内蔵Dockコントロールパネルで簡単操作
- 多言語対応（英語、中国語、日本語）
- Windowsインストーラーでワンクリックインストール/アンインストール

---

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

**アンインストール**：
- Windows設定 → アプリ → "OBS Alpha Packer" を検索 → アンインストール

### macOS

[Releases](https://github.com/sunflowerfa/alphaPacker/releases) から `obs-alpha-packer-macos.zip` をダウンロードし、解凍して `.plugin` ファイルを以下にコピー：

```
~/Library/Application Support/obs-studio/plugins/
```

---

## 動作原理

```
元画像 (1920x1080)                パッキング後 (1920x2160)
┌─────────────────┐              ┌─────────────────┐
│                 │              │   RGBカラー     │
│   RGBAフレーム  │      →       │   (上半分)      │
│                 │              ├─────────────────┤
└─────────────────┘              │   Alphaグレー   │
                                 │   (下半分)      │
                                 └─────────────────┘
```

Alphaチャンネルは下半分にグレースケール画像として保存されます（白=不透明、黒=透明）。後処理でトラックマットを使用して透明度を復元します。

---

## クイックスタート

### 1. Dockパネルを開く

メニュー → **表示** → **Alpha Packer**

### 2. 録画設定

| 設定 | 説明 |
|------|------|
| **ターゲットソース** | 録画する透明ソースを選択（例：Spout、ブラウザソース） |
| **出力ディレクトリ** | ファイル保存場所 |
| **エンコーダー** | 推奨：NVENC HEVC または x264 |
| **レート制御** | 推奨：CQP |
| **CQP値** | 15-20（小さいほど高品質） |

### 3. 録画開始

**録画開始** をクリック → 完了したら **録画停止** をクリック

---

## 解像度対応

### 自動処理

プラグインは解像度制限を自動検出して処理します：

| ソース解像度 | パッキング後 | 処理方法 |
|--------------|--------------|----------|
| 1080p (1920×1080) | 1920×2160 | 直接録画 |
| 4K (3840×2160) | 3840×4320 | 直接録画 |
| 8K (7680×4320) | 7680×8640 | 自動スケーリング |

### 8Kソース処理

パッキング後の8K高さがNVENC制限（8192）を超える場合：

1. **自動フォールバック**：x264 → NVENC HEVC/AV1
2. **自動スケーリング**：8192以内に等比率スケール（約5%の解像度損失）
3. **完全なフレーム**：クロップなし、完全なコンテンツを保持

---

## 推奨設定

| 用途 | エンコーダー | レート制御 | 値 | 備考 |
|------|--------------|------------|-----|------|
| **高品質** | NVENC HEVC | CQP | 15-18 | 推奨、ハードウェア加速 |
| **互換性** | x264 | CQP | 18-22 | ソフトウェアエンコード、CPU使用率高 |
| **小ファイル** | NVENC H.264 | CBR | 10-20 Mbps | ファイルサイズ小 |

---

## 後処理

編集ソフトで透明度を復元します。

> **ファイル構造**：4Kソース（3840×2160）の場合、パッキング後のファイルは3840×4320（高さ2倍）。上半分はRGBカラー、下半分はAlphaグレースケール（白=不透明、黒=透明）。

### Premiere Pro

4Kプロジェクトの例（1080p/2Kは比例してスケール）：

1. **シーケンス作成**：解像度 3840×2160（元のサイズ、4320ではない）
2. **素材を2回インポート**：タイムラインにドラッグ、オーディオをアンリンクして1トラックのみ保持
   ```
   V2: alpha_pack.mp4  ← Alphaグレースケールレイヤー（マット）
   V1: alpha_pack.mp4  ← RGBカラーレイヤー（コンテンツ）
   ```
3. **V2の位置調整**：エフェクトコントロール → モーション → 位置 = `1920.0, 0.0`
4. **V1の位置調整**：エフェクトコントロール → モーション → 位置 = `1920.0, 2160.0`
5. **トラックマット適用**：**V1（コンテンツレイヤー）** に「トラックマットキー」エフェクトを追加
   - マット：**ビデオ2**（Alphaレイヤー）を選択
   - 合成方法：**マット輝度**

### After Effects

4Kコンポジションの例：

1. **コンポジション作成**：解像度 3840×2160
2. **素材を2回追加**：
   ```
   レイヤー1: alpha_pack  ← Alphaグレースケールレイヤー（マット、上）
   レイヤー2: alpha_pack  ← RGBカラーレイヤー（コンテンツ、下）
   ```
3. **レイヤー1の位置**：`1920, 0`
4. **レイヤー2の位置**：`1920, 2160`
5. **トラックマット列を有効化**：レイヤー名を右クリック → 列 → モード
6. **マット設定**：レイヤー2のトラックマットで **「ルミナンスマット "レイヤー1"」** を選択

#### 黒エッジ修正：プリコンポーズ法（推奨）

> **重要**：AEとPRはデフォルトのAlpha処理モードが異なります。この手順なしでは、半透明エッジに黒フリンジが発生します。

トラックマット設定完了後：

1. **プリコンポーズ**：両方のレイヤーを選択、右クリック → **「プリコンポーズ」**
   - **「すべての属性を新規コンポジションに移動」** をチェック
   - 「透明キャラクター」などと名前を付ける
2. **エフェクト適用**：プリコンプレイヤーを選択、**「カラーマット削除」** エフェクトを検索して追加
   - 場所：エフェクト → チャンネル → カラーマット削除
   - このエフェクトはAlphaチャンネルを使用してプリマルチプライされた黒背景を逆算して削除
3. **完了**：黒エッジがすぐに消えます

### DaVinci Resolve

4Kタイムラインの例：

1. **タイムライン作成**：解像度 3840×2160
2. **素材を2回配置**
3. **トラック2（上）位置Y**：**-1080**（シーケンス高さの半分上にオフセット）
4. **トラック1（下）位置Y**：**+1080**（下にオフセット）
5. **トラック1合成**：「トラックマットを使用」を有効化、トラック2をソースとして選択

### 位置リファレンス（4K 3840×2160）

| ソフトウェア | Alphaマットレイヤー位置 | RGBコンテンツレイヤー位置 | マット設定 |
|--------------|-------------------------|---------------------------|------------|
| Premiere Pro | (1920, 0) | (1920, 2160) | コンテンツレイヤーにトラックマットキー追加 |
| After Effects | (1920, 0) | (1920, 2160) | コンテンツレイヤーでルミナンスマット選択 |
| DaVinci Resolve | Y = -1080 | Y = +1080 | コンテンツレイヤーでトラックマット使用 |

> **他の解像度**：位置値を比例してスケール。1080pソースの場合、X中心は960、Yオフセットは1080。

---

## フィルターモード（オプション）

Dockパネル以外に、他の録画プラグインと組み合わせてフィルターモードを使用できます：

1. **ソースクローン** を追加 → 透明ソースを選択
2. ソースクローンを右クリック → フィルター → **Alphaチャンネルパッカー** を追加
3. **Source Record** などのプラグインで録画

---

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

### インストーラービルド（Windows）

```powershell
cd installer
.\build-installer.ps1
```

[Inno Setup 6](https://jrsoftware.org/isdl.php) が必要です。

---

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
            └── zh-CN.ini
```

### macOS

```
~/Library/Application Support/obs-studio/plugins/
└── obs-alpha-packer.plugin/
```

---

## FAQ

**Q: プレビューが黒い？**
A: ターゲットソースが選択されており、コンテンツを出力しているか確認してください。

**Q: 録画ファイルはどこ？**
A: 出力ディレクトリ内、ファイル名：`alpha_pack_YYYYMMDD_HHMMSS.mp4`

**Q: 8K録画が失敗する？**
A: 8Kパッキングがエンコーダー制限を超えています。プラグインは自動スケール（約5%解像度損失）。それでも失敗する場合はソース解像度を下げてください。

**Q: エンコーダーエラー？**
A: プラグインは自動検出して互換性のあるエンコーダーにフォールバックします。x264が失敗するとNVENC HEVCを試みます。

**Q: アンインストール方法は？**
A: Windows設定 → アプリ → "OBS Alpha Packer" を検索 → アンインストール

**Q: どの透明ソースがサポートされている？**
A: Spout、NDI、ブラウザソース、PNG画像、Alpha動画、一部のゲームキャプチャなど。

---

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

---

## 謝辞

- [OBS Studio](https://obsproject.com/)
- [Inno Setup](https://jrsoftware.org/isinfo.php)

---

## ライセンス

このプロジェクトは **GNU General Public License v3.0** でライセンスされています。

詳細は [LICENSE](LICENSE) ファイルを参照してください。

```
Copyright (C) 2026 Sunflowerfa

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
```
