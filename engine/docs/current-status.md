# Sunny Engine 現在の進捗

Sunny EngineはWindows向けの2Dゲームエンジン。名前空間は `sunny`。既存のDxLib版ゲームの移行に先立ち、独立した `sunny_demo` でエンジンの機能を確認している。画像・図形・多言語テキストの描画と、実行中の文字列変更に対応している。

## ビルドと確認

Windows上でMinGW-w64のGCC、C++20、CMake、Ninja、Vulkan SDKを使用する。GLSLはSDKの `glslc` でコンパイルする。CMakeターゲットは静的ライブラリの `sunny_engine` と実行ファイルの `sunny_demo`。ビルド出力とclangd用の `compile_commands.json` は `engine/out/gcc/` に生成される。

リポジトリ直下で実行する。

```powershell
.\engine\scripts\build.bat
.\engine\scripts\run.bat
.\engine\scripts\run.bat --smoke-test
```

通常起動では、チェッカーとマッチ棒のPNG、日本語・簡体字中国語・韓国語のサンプル、文字幅を示す下線、矩形・線・三角形を確認できる。マッチ棒は左クリックまたは左右矢印で選択でき、Escで選択を解除する。選択中のマッチ棒は大きく、はっきり表示され、その下のメッセージも切り替わる。SpaceでBGMのループ再生と停止を切り替え、Enterで効果音を鳴らす。上下矢印で現在のBGMと次に鳴らす効果音の音量を変更する。

スモークテストでは、起動直後・リサイズ後・最小化からの復帰後のフレーム提示、固定時間ステップでの押下・保持・解放、リサイズ後のクリックによるマッチ棒の選択とメッセージ切り替え、3言語のラスター画像と文字幅を確認する。Vulkan検証レイヤーを有効にして動作確認済み。

音声のスモークテストでは、MP3をデコードし、同じ素材から複数の再生を開始する。再生を個別に停止できること、単発再生の終了後もループが続くこと、再生中に音量を変更できることを確認する。実行にはXAudio2で利用できるオーディオ出力が必要。

## 実装済みの機能

| 領域 | 現在の仕様 |
| --- | --- |
| ウィンドウと画面表示 | Win32でウィンドウを作成し、Vulkanのスワップチェーンで画面に表示する。リサイズ時にスワップチェーンを作り直し、最小化中はゲーム更新と描画を休止する。 |
| 座標 | デモの論理解像度と起動時のクライアント領域はともに1600×900。`WindowConfig` の `client_width` と `client_height` で初期サイズを指定でき、省略時は論理解像度を使う。原点は左上でYは下向き。リサイズ時は縦横比を維持し、描画とマウス入力で同じ座標変換を使う。 |
| ゲーム更新と入力 | `OnUpdate` は固定60 Hzで呼ばれ、時間刻みは秒単位で渡される。キーボードとマウスの `down`、`pressed`、`released` を参照できる。押下と解放は次の更新まで保持し、その更新の後に消去する。マウスの現在位置と押下位置は論理座標で、描画領域の外では値を持たない。 |
| 画像 | `Texture::Draw` で中心位置・拡大率・回転角・不透明度を指定する。回転はラジアンで正方向が時計回り。PNG のアルファと指定した不透明度を掛け合わせて合成する。 |
| 図形と重なり | `Triangle`、`Rectangle`、`Line` はそれぞれ `Draw` を持つ。線の太さは論理ピクセルで指定する。画像・図形・文字は `Draw` を呼んだ順に描画し、後で呼んだものほど手前に重なる。 |
| 文字 | `Font::Draw` に文字列と左上の位置を渡す。DirectWrite でレイアウトし、Direct2D でラスター化する。文字列が変われば次の描画で表示が切り替わる。`TextStyle` で書体、ロケール、サイズを指定する。 |

## 現行APIとデータの寿命

ゲーム側では [`<sunny_engine.hpp>`](../include/sunny_engine.hpp) をインクルードする。ゲームは [`IGameBase`](../src/application/i_game_base.hpp) を実装し、`std::unique_ptr` で `SunnyEngine` に所有権を渡す。`Initialize` でウィンドウと Vulkan を初期化し、`Run` でゲームを一度実行する。エンジンのデストラクタでゲームと描画リソースを解放する。使用例は [`demo/main.cpp`](../demo/main.cpp) にある。

- ゲームは `OnStart` と `OnUpdate` でエンジンが所有する同じ `ResourceLoader&` を受け取る。`ResourceLoader::LoadTexture` は PNG のパスまたは RGBA8 の `TextureView` を受け取り、`std::optional<std::shared_ptr<Texture>>` を返す。ピクセルはテクスチャが所有し、初回描画時に GPU へ転送する。実行中にも画像を読み込める。転送に失敗した場合は `Run` がエラーを返す。
- `ResourceLoader::LoadFont` は `std::optional<std::shared_ptr<Font>>` を返す。フォントごとに最近使った最大8件の文字画像を保存する。画像もフォントもポインタのコピーで共有できる。描画に記録した画像はそのフレーム中に保持し、参照がなくなった GPU 画像は次の描画準備で、直前のフレームが完了してから解放する。終了時は残りをエンジンが解放する。
- `ResourceLoader::LoadSound` は Media Foundation で MP3 全体を PCM にデコードし、共有可能な `Sound` を返す。`sound->Play(audio, {.loop = true, .volume = 0.5f})` は XAudio2 2.8 で独立した再生を開始し、`SoundPlayback` を返す。読み込みと再生開始は失敗時に `std::nullopt` を返す。再生ハンドルから `IsPlaying`、`Stop`、`SetVolume` を呼べる。音量は 0.0～1.0 の線形倍率。`AudioContext&` は `OnStart` と `OnUpdate` の各呼び出し中だけ有効。再生中の PCM はエンジンが保持する。
- `OnUpdate` は固定 60 Hz で呼ばれる。`Input` とそのアクセサーが返す参照は呼び出し中に利用し、押下位置を後で使う場合は値をコピーする。
- `OnDraw(DrawContext& draw)` の中で、`texture->Draw(draw, placement)`、`rectangle.Draw(draw)`、`font->Draw(draw, text, position)` のように描画を記録する。コンテキストはコールバック中のみ使える。
- マッチ棒の選択判定はデモ側の処理。回転と拡縮を逆変換して PNG のアルファを調べ、重なっている場合は手前のマッチ棒を選ぶ。

## 次の作業

- 既存のDxLib版ゲームの移行。エンジンの検証用デモで必要な機能が揃った段階で着手する。
