# Sunny Engineについて

## 簡単な説明

DxLibやSiv3Dのような2Dゲームの作成のための独自の自作ゲームエンジンです。3D表示は行いません。
APIの思想はC++ベースであり、DxLibのようなC言語互換はほぼ提供しません。
マルチプラットフォームに対応できれば理想ですが、現時点ではWindowsにのみ対応します。

(なお、ユーザーはnvimで作業を行っています。)

## 使用する技術

- VulkanをSunny Engineの2D描画と画面表示に使用する。シェーダーはGLSLで記述し、Vulkan SDKの `glslc` でSPIR-Vにコンパイルする。
- Windowsを対象とし、ウィンドウ管理とキーボード・マウス入力にはWin32 APIを使用する。
- PNGのデコードにはWindows Imaging Component（WIC）を使用する。
- テキストのレイアウトと幅計測にはDirectWrite、ビットマップへの描画にはDirect2Dを使用する。生成したビットマップはVulkanで画面に描画する。
- エンジンはC++20で実装し、MinGW-w64のGCC（`g++`）、CMake、Ninjaでビルドする。

## 設計規定

- Google C++ Sytle Guideに基づいて作成する
- タブではなく空白を使用し、空白の幅は2とする
- 改行はLFにする
- 文字コードはUTF-8にする
- ファイル先頭に@fileでファイル名を記載する
- ファイル名記載の下にコピーライト表記を入れる(署名はTaisei Hasegawaで)
- コメントは日本語で記述する。通常のコメントは `//`、Doxygen コメント（`@file`、`@copyright`、`@brief` など）は `//!` を使用する。可能な限りブロックコメントは避ける

