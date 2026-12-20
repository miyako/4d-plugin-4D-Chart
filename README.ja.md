# 4D Chart

[English](README.md) | 日本語

従来の **4D Chart** プラグインを置き換える、macOS（universal: arm64 + x86_64）と
Windows（x64）対応のプラグインです。`CT` コマンドの体系はそのままに、QuickDraw と PICT を
Skia による描画と PNG・JPEG・PDF・SVG 出力に置き換えています。

- *4D Chart 2004 ランゲージリファレンス* の **`CT` コマンド全 115 件**。各コマンドの構文、
  スレッドセーフ、仕様の違いは[互換性一覧](docs/compatibility.md)を参照してください。
- **14 種類のグラフ**: 面、縦棒、ピクチャー、折れ線、散布図、円、極座標、XY、
  3D の縦棒・折れ線・面・曲面・三角・スパイク。
- **オフスクリーン**: `CT New offscreen area` で作成し、`CT Area to picture` や
  `CT SAVE DOCUMENT` で PNG・JPEG・PDF・SVG に出力できます。多くのコマンドはスレッドセーフで、
  プリエンプティブプロセスで使えます。
- **フォーム上での編集**: フォームに **Chart** タイプのプラグインエリアを置くと、メニュー、
  グラフ・オブジェクトツールバー、選択、移動とサイズ変更、テキスト編集、グラフ部品の選択が
  使えます。ライト／ダーク表示と高解像度ディスプレイに対応します。
- 全体で **Unicode** を扱い、日本語や絵文字はフォントの代替で表示します。整数引数は 32 ビットです。

状況: バージョン 0.1、未リリースです。フォーム上のエリア、日本語入力、印刷（フォームの印刷、
`CT PRINT`、ページ設定）は、macOS と Windows の実際の 4D フォームで検証済みです。Windows の印刷は
Microsoft Print to PDF でのみ確認しています。検証済みの範囲と残りの課題は[開発計画](docs/PLAN.md)にあります。

Windows の 4D は既定でフォームを Direct2D で印刷するため、プラグインエリアは空白になります。
チャートエリアを含むフォームを印刷する前に、GDI の印刷レイヤーを有効にしてください:
`SET PRINT OPTION(Legacy printing layer option; 1)`。

## 例

```4d
var $area; $chart : Integer
ARRAY TEXT($categories; 2)
ARRAY TEXT($series; 3)
ARRAY REAL($values; 6)  // シリーズ順: カテゴリー n × シリーズ m
$categories{1}:="Sunnyoaks"
$categories{2}:="Valley"
$series{1}:="1990"
$series{2}:="1992"
$series{3}:="1994"
$values{1}:=1000
$values{2}:=600
$values{3}:=1250
$values{4}:=975
$values{5}:=800
$values{6}:=1100

$area:=CT New offscreen area
$chart:=CT Chart arrays($area; 2; 1; $categories; $series; $values)
CT SET TITLE ATTRIBUTES($area; $chart; 2; 2; 3; "生徒数")
CT SAVE DOCUMENT($area; System folder(Desktop)+"students.pdf"; "PDF"; -1)
var $picture : Picture
$picture:=CT Area to picture($area; -2)  // CT PICTURE TO AREA でグラフに戻せる PNG
CT DELETE OFFSCREEN AREA($area)
```

## 従来版との主な違い

詳細は[互換性一覧](docs/compatibility.md)を参照してください。

- カラー値（Longint）は `0x00RRGGBB` です。従来どおり `CT RGB to color` や `CT Index to color` を使えます。
- ピクチャーは PICT ではなく PNG で、グラフのドキュメントを埋め込んでいます。
- ドキュメントはバージョン付きの JSON 形式です。従来のバイナリ形式は開けません
  （[理由と移行方法（英語）](docs/legacy-formats.md)）。
- `CT PRINT` と `CT PRINT MERGE` は 4D のカレントプリンター（`SET CURRENT PRINTER`）で印刷し、
  指定があればシステムの印刷ダイアログを表示します。4D の印刷先がファイル
  （`SET PRINT OPTION(Destination option; 2; path)`）のときはダイアログなしでそのファイルに
  出力します（macOS では PDF、Windows では Microsoft Print to PDF を使用）。印刷先が PDF ファイル
  （3、macOS のみ）のときは PDF を直接書き出します。
- テンプレートは従来版と同じように使えます。ファイル > テンプレートとして保存
  （`CT DO COMMAND(area; 1006)`）で、エリアのドキュメントをデータベースフォルダーに `<エリア名>_`
  として保存し、フォーム上の同じ名前のエリアは新規作成時にこのテンプレートから始まります。
  クライアント/サーバーでは既定でサーバーに保存します（エリアプロパティ 0 と 1）。テンプレートは
  新しい形式のドキュメントで、従来のバイナリ形式のテンプレートは読み込めません。
- フィールド参照と式参照はライブ参照です。`CT DO COMMAND(area; 6006)` でラベル表示と値表示を
  切り替えます。
- 画面の表示（メニュー、ツール、ダイアログ、`CT MENU STATUS` の名前）は英語、日本語、フランス語、
  ドイツ語、スペイン語に対応しています。4D の言語（`Get database localization`）に従います。
  拡張のエリアプロパティ 100 で言語を指定できます。例: 日本語は `CT SET AREA PROPERTY(area; 100; 2)`、
  エリアに -1 を渡すと以降に作成するすべてのエリアに適用されます。英語以外の訳は、ネイティブ
  スピーカーによる確認前の草案です。
- ダイアログはエリアの中に表示するパネルです。`CT DO COMMAND` はパネルを開いたまま戻ります
  （従来版はダイアログが閉じるまで待ちました）。オフスクリーンエリアにはダイアログがありません（エラー 4）。

## ビルド

```bash
git clone --recurse-submodules https://github.com/miyako/4d-plugin-4D-Chart.git
```

```bash
cmake -S Chart -B Chart/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

```bash
cmake --build Chart/build --config Release --parallel
```

```bash
ctest --test-dir Chart/build -C Release --output-on-failure
```

プラグインは `Chart/Chart-test/Plugins` に出力されます。構成時に固定版の Skia 静的ライブラリ
（[JetBrains skia-pack](https://github.com/JetBrains/skia-pack) m144）をダウンロードし、
SHA-256 を確認します。Windows では Visual Studio の **ClangCL** ツールセットを使います。

設計は [DESIGN.md](DESIGN.md)、進捗は [docs/PLAN.md](docs/PLAN.md) にあります。
コマンド一覧の元データは `Chart/commands.json` で、`python3 tools/gen_plugin_tables.py` で
manifest、セレクター表、互換性一覧を再生成します。

サードパーティーのライセンスは [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES) にあります。
`ctest` は静的リンクされたコードがこの一覧と一致することを確認します。

## リリースパイプライン

ワークフローは、このリポジトリに含まれる正規の[ネイティブプラグインパイプライン](docs/plugin-pipeline.md)
から生成しています。変更する前に [SKILL.md](SKILL.md) を読んでください。リリース用の操作は
**Bump version**（`VERSION` のみコミット）と **Build**（テスト、署名、公証、`vVERSION` の公開。
バージョンやタグの入力はありません）の 2 つです。署名なしの **Build and Test** はプッシュと
プルリクエストのたびに実行されます。

## ライセンス

このプラグインのコードは MIT です。サードパーティーのコンポーネントはそれぞれのライセンスに従います。
