[English](README.en.md) | [日本語](README.md)

# elf2x68k-sx

[elf2x68k](https://github.com/yunkya2/elf2x68k) クロスツールチェーン用の
SX-WINDOW 開発環境です。X68000 のウィンドウシステム SX-WINDOW
(Human68k 上で動作) 向けの GUI アプリケーションを、自作の起動コードと
SX コールラッパを使って、現代のホスト環境からビルドできます。
X68000 ネイティブのビルドツールは不要です。

## 内容

- **SX 専用起動コード** (`sxstart.s` + `sxinit.c`): 純正の `__MAINR.O` を
  置き換えるもの。Xcmdhead モジュールヘッダ、未掲載コール $A41E による
  タスク化、SX メモリマネージャ経由のヒープ/スタック確保、argc/argv/
  environ の構築、atexit と終了時の標準出力フラッシュまで備えます。
- **SX コールラッパ 651 関数**: 手書きの 23 関数 (`sxglue.s`) と、純正
  SXLIB.L のラッパコードを実測抽出して機械生成し、**原本とバイト単位で
  一致を検証した** 628 関数 (`libsxglue.a`、ソースは `samples/glue_parts/`)。
- **リソース作成手順**: 純正のリソースリンカを使わず、SX アプリ自身が
  リソースマネージャ経由で `.LB` ファイルを書く方式 (`tools/resmake.c`、
  利用側の例 `tools/respic.c`)。
- **純正開発キット Workroom SX-68K のサンプル全 34 件** を本環境で
  ビルドできる形で収録 (`samples/`)。全件エミュレータ (pix68k、
  SX-WINDOW ver3.1) で起動確認済みです。

## 必要なもの

- elf2x68k クロスツールチェーン (`m68k-xelf-gcc` 等) が `PATH` にあること。
- 実行側には X68000 実機またはエミュレータ上の SX-WINDOW ver3.1 が
  必要です。本リポジトリには SX-WINDOW 本体や純正開発キットの
  バイナリは含みません (「ライセンスと由来」参照)。

## ビルド

標準ウィンドウのスケルトン:

```sh
make            # skeleton-b.x (15,668 バイト) が生成される
```

このビルドは再現性があり、クリーンなチェックアウトから生成した
`skeleton-b.x` の md5 は `2e0b321fa484ccf37ff4302cfeae8eb3` です。

キットのサンプル:

```sh
samples/build_sample.sh eventwr   # samples/eventwr/eventwr.x が生成される
```

イメージサイズには注意点があります。(text+data+bss) を 8 で割った
余りが 4 のイメージは、タスク化の際に SX カーネルが拒否します。
Makefile とサンプルビルドスクリプトは `fixsize.py` で自動調整します。

## 既知の制限 (実測、詳細は docs/)

- `system()` や spawn 系を呼ぶと SX ごと落下します。使用禁止です。
- `clock()` は SX タスク内では常に -1 を返します。
- 環境変数は SX のタスク環境 (実質 `path` のみ) が前提です。
- DOS から直接起動する経路 (FSX 常駐 + COMMAND.X シェル) では、
  elf2x68k 製バイナリ全般がタスク化で落下します。SX から起動して
  ください。SX アプリに限らない elf2x68k 全般の既存問題です。
- 目覚まし時計サンプルの music3 連携は全 13 関数を実装済みです
  (常駐 OPMDRV3.X へ IOCS $F0 経由)。DOS レベルでは発音を録音で
  確認済みですが、SX 文脈で実際にアラームが鳴る場面は未検証です
  (詳細は `docs/MUSIC-NOTES.md`)。

## ドキュメント

詳細な調査ノートは `docs/` にあります。

- `SXSTART-NOTES.md` — 起動コードの設計とタスク化モデルの実測
- `SXCALL-NOTES.md` — SX 呼び出し規約と SXLIB.L の抽出
- `RESOURCE-NOTES.md` — `.LB` リソースファイルの形式と作成手順
- `CLIB-NOTES.md` — SX タスク文脈での C ライブラリの挙動
- `DEBUG-NOTES.md` — デバッガの検討 (純正 SDB.X と ix68k MCP)
- `BOOK-NOTES.md` — 参照した SX-WINDOW 書籍 2 冊の調査
- `MUSIC-NOTES.md` — music3 ライブラリと OPMDRV3.X のインターフェース仕様

## ライセンスと由来

本プロジェクトは SX-WINDOW 開発キットのソフトウェアを解析・改変した
成果物であり、キットの許諾条件 (無償配布のみ、ソースコードと
オブジェクトコードの同時配布、許諾文書の添付、著作権表示の保持) に
従って配布します。許諾文書 (日本語、Shift_JIS) は
`docs/SX-LICENSE.txt` にあります。どのファイルがキット由来で、
どれが本プロジェクトの成果物かは `NOTICE.md` を参照してください。
原ソフトウェアの権利者は許諾文書に記載のとおり、シャープ、ハドソン、
計測技研、アクセス、アイエヌシーです。
