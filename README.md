[English](README.en.md) | [日本語](README.md)

[![ubuntu](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/ubuntu.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/ubuntu.yml)
[![wsl](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/wsl.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/wsl.yml)
[![macos](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/macos.yml/badge.svg)](https://github.com/renatus-novus-x/elf2x68k-sx/actions/workflows/macos.yml)

![SX-WINDOW 風のウィンドウを重ねた elf2x68k-sx のバナー](docs/social-preview.png)

# elf2x68k-sx

[elf2x68k](https://github.com/yunkya2/elf2x68k) クロスツールチェーン用の
SX-WINDOW 開発環境です。X68000 のウィンドウシステム SX-WINDOW
(Human68k 上で動作) 向けの GUI アプリケーションを、自作の起動コードと
SX コールラッパを使って、現代のホスト環境からビルドできます。
X68000 ネイティブのビルドツールは不要です。

## SX-WINDOW と、このリポジトリでできること

SX-WINDOW は、X68000 の OS である Human68k の上で動作する
ウィンドウシステムです。ウィンドウ、メニュー、ダイアログといった
部品を使い、マウス操作にイベントで応答する GUI アプリケーションが
作れます。

このリポジトリは、その SX-WINDOW 向けアプリケーションを、
Ubuntu / WSL2 / macOS のホスト上でクロスビルドするための開発環境です。
純正の開発キットが前提にしていた起動コード (`__MAINR.O`) の置き換えと、
651 個の SX コールラッパ、純正開発キット Workroom SX-68K の
サンプル全 34 件のビルド手順を含みます。ビルドしたアプリケーションは
X68000 実機またはエミュレータ上の SX-WINDOW ver3.1 で動作します。

## クイックスタート

### 1. 前提と、XC ライブラリ環境の用意

このリポジトリは、elf2x68k に SX-WINDOW 用の部品を追加する
ツールキットです。elf2x68k 自体は含みませんので、先に
elf2x68k を導入してください (導入方法は
[elf2x68k の配布ページ](https://github.com/yunkya2/elf2x68k/releases)
を参照。Linux / Windows 向けにはバイナリがあり、macOS では
Homebrew tap `brew install yunkya2/tap/elf2x68k` が使えます)。

既定のビルド経路 (XC ライブラリ) には、XC ライブラリ環境が
要ります。同梱のスクリプトが、お手持ちの elf2x68k へ
XC ライブラリ環境を追加します (追加したファイルは記録され、
アンインストールスクリプトでその分だけを除去できます)。

```sh
git clone https://github.com/renatus-novus-x/elf2x68k-sx.git
cd elf2x68k-sx
./prepare_toolchain.sh ~/m68k-xelf
    # 引数: 導入済み elf2x68k の場所 (bin のあるフォルダ)
export PATH=~/m68k-xelf/bin:$PATH
python3 -m pip install lhafile   # 取得スクリプト用。入っていない場合のみ
```

Newlib 経路だけを使う場合はこの用意は不要で、お手持ちの
elf2x68k をそのまま使えます。経路の考え方は
「ビルド経路の使い分け」を参照してください。

macOS で elf2x68k の導入自体が重い場合は、本リポジトリの
リリース資産 (完成品ツールチェーン) を使う手順も残してあります
(「ビルドの詳細と再現性」の節を参照)。

### 2. スケルトンをビルドする

```sh
samples/fetch_sources.sh   # キットのスケルトンとヘッダを取得 (初回のみ)
./build.sh                 # skeleton-xc.x (7,816 バイト) が生成される
```

スケルトンは標準ウィンドウを開く最小の SX アプリケーションで、
自分のアプリケーションの土台になります。

### 3. SX-WINDOW 上で実行する

実行側には SX-WINDOW ver3.1 が必要です。X68000 LIBRARY で
[SX-WINDOW ver3.1 が無償配布](http://www.retropc.net/x68000/software/sharp/sxwindow/)
されています (イメージ一式 `SXWIN311.LZH` 〜 `SXWIN316.LZH`)。
ダウンロードしたイメージをエミュレータにセットするか、実機用の
フロッピーディスクに書き込んで SX-WINDOW を起動してください。

ビルドした `skeleton-xc.x` を SX-WINDOW のディスクにコピーすれば、
ファイラからダブルクリックで起動できます。Human68k の
コマンドラインから直接実行することもでき、その場合は
SX カーネルが自動で起動してウィンドウが開きます
(カーネルが見つからない場合はエラーを表示して終了します)。

## 自分のアプリケーションを作る

- 起点は `skeleton.c` です。ウィンドウの生成、イベントループ、
  終了処理といった SX アプリケーションの基本構造が一通り入って
  いるので、これをコピーして書き換えるのが早道です。
- SX コール (ウィンドウや描画などの機能呼び出し) は `include/` の
  ヘッダで宣言されています。呼び出し方はキットのサンプルが
  実例になります。
- やりたいこと別に、最初に読むとよいサンプルは次のとおりです。

| やりたいこと | サンプル |
|---|---|
| ウィンドウとイベントの基本 | eventwr |
| 文字と図形の描画 | textwr、figure |
| ボタンなどのコントロール | buttun、radio、check、pcontrol |
| ダイアログとメニュー | dialog、mitem |
| ファイル操作 | fileop |
| 文字入力と編集 | inpout、tedit |
| 画像の表示と編集 | gimage、spaint |

キットのサンプルをビルドするには、先に取り込みが必要です
(ソースは本リポジトリに含まれず、取り込み時に自動で
ダウンロードされます)。

```sh
samples/import_samples.sh              # キットを取得して取り込む
samples/build_sample_xc.sh eventwr     # samples/eventwr/eventwr-xc.x が生成される
samples/build_all.sh                   # 取り込んだ全サンプルをまとめてビルド
                                       # (XC ライブラリ経路。Newlib 経路は引数 newlib)
```

## サンプル

純正開発キット Workroom SX-68K のサンプル全 34 件を本環境でビルドし、
SX-WINDOW ver3.1 上で起動した画面です (ウィンドウ部分のみ切り抜き)。
フル画面を元の解像度で見たい場合は [ギャラリー](docs/GALLERY.md) を
参照してください。

### 基礎編

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/skeleton.png" width="240"><br>標準ウィンドウ (skeleton)</td>
<td align="center" valign="top"><img src="docs/screenshots/eventwr.png" width="240"><br>イベント描画 (eventwr)</td>
<td align="center" valign="top"><img src="docs/screenshots/textwr.png" width="240"><br>文字列描画 (textwr)</td>
<td align="center" valign="top"><img src="docs/screenshots/attrib.png" width="240"><br>文字属性設定 (attrib)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/figure.png" width="240"><br>図形表示 (figure)</td>
<td align="center" valign="top"><img src="docs/screenshots/buttun.png" width="240"><br>文字ボタン (buttun)</td>
<td align="center" valign="top"><img src="docs/screenshots/radio.png" width="240"><br>ラジオボタン (radio)</td>
<td align="center" valign="top"><img src="docs/screenshots/check.png" width="240"><br>チェックボックス (check)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/slide.png" width="240"><br>スライドボリューム (slide)</td>
<td align="center" valign="top"><img src="docs/screenshots/adjust.png" width="240"><br>数値調整ボタン (adjust)</td>
<td align="center" valign="top"><img src="docs/screenshots/scroll.png" width="240"><br>スクロール (scroll)</td>
<td align="center" valign="top"><img src="docs/screenshots/pcontrol.png" width="240"><br>複数コントロール (pcontrol)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/edialog.png" width="240"><br>エラーダイアログ (edialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/wdialog.png" width="240"><br>踏切ダイアログ (wdialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/dialog.png" width="240"><br>ダイアログ (dialog)</td>
<td align="center" valign="top"><img src="docs/screenshots/mitem.png" width="240"><br>メニュー (mitem)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/tmenu.png" width="240"><br>タイトル付メニュー (tmenu)</td>
<td align="center" valign="top"><img src="docs/screenshots/subwin.png" width="240"><br>サブウィンドウ (subwin)</td>
<td align="center" valign="top"><img src="docs/screenshots/inpout.png" width="240"><br>文字列入出力 (inpout)</td>
<td align="center" valign="top"><img src="docs/screenshots/cprint.png" width="240"><br>文字印字 (cprint)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/comm.png" width="240"><br>タスク間通信 (comm)</td>
<td align="center" valign="top"><img src="docs/screenshots/drag.png" width="240"><br>ドラッグ (drag)</td>
<td align="center" valign="top"><img src="docs/screenshots/fileop.png" width="240"><br>ファイル操作 (fileop)</td>
</tr>
</table>

### 応用編

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/sedit.png" width="240"><br>簡易エディタ (sedit)</td>
<td align="center" valign="top"><img src="docs/screenshots/spaint.png" width="240"><br>簡易ペイント (spaint)</td>
<td align="center" valign="top"><img src="docs/screenshots/sdraw.png" width="240"><br>簡易ドロー (sdraw)</td>
<td align="center" valign="top"><img src="docs/screenshots/gimage.png" width="240"><br>イメージ編集 (gimage)</td>
</tr>
</table>

### 実用編

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/tedit.png" width="240"><br>テキストエディタ (tedit)</td>
<td align="center" valign="top"><img src="docs/screenshots/alarm.png" width="240"><br>目覚まし時計 (alarm)</td>
<td align="center" valign="top"><img src="docs/screenshots/cash.png" width="240"><br>小遣い帳 (cash)</td>
<td align="center" valign="top"><img src="docs/screenshots/chart.png" width="240"><br>チャート (chart)</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/paint.png" width="240"><br>ペイント (paint)</td>
<td align="center" valign="top"><img src="docs/screenshots/bomb.png" width="240"><br>爆弾ゲーム (bomb)</td>
</tr>
</table>

### 福袋

<table>
<tr>
<td align="center" valign="top"><img src="docs/screenshots/seditf.png" width="240"><br>簡易エディタ(福袋) (seditf)</td>
</tr>
</table>

## ビルド経路の使い分け

本リポジトリには、elf2x68k を使う 2 経路と純正環境の、
計 3 つのビルド経路があります。目的によって使い分けてください。

- **XC ライブラリ経路 (elf2x68k + XC ライブラリ、既定)** —
  成果物のビルドにはこの経路を使います。純正 XC の C ライブラリで
  リンクするため挙動が純正に近く、生成物も最小です。入口は
  `./build.sh` と `samples/build_sample_xc.sh` です。
- **Newlib 経路 (elf2x68k + Newlib / libx68k)** — C ライブラリ
  内部に手を入れる仕事にはこの経路を使います。libx68k や Newlib の
  不具合を直したり挙動を変えたりできるのは、この経路だけです。
  入口は `make` (`./build.sh newlib`) と `samples/build_sample.sh`
  です。
- **純正 XC 経路** — X68000 実機またはエミュレータの中で
  純正開発環境 (XC 2.1) でビルドする経路です。挙動の真値の
  確認にはこの経路を使います (この経路のスクリプトは本リポジトリ
  には含まれません)。

キットサンプル全 34 件と書籍サンプル全 5 件では、Newlib 経路と
XC ライブラリ経路の生成物の画面表示が一致することを確認しています。

## ビルドの詳細と再現性

### 収録物とその作り方

- **SX 専用起動コード** (`sxstart.s` + `sxinit.c`): 純正の `__MAINR.O` を
  置き換えるもの。Xcmdhead モジュールヘッダ、未掲載コール $A41E による
  タスク化、SX メモリマネージャ経由のヒープ/スタック確保、argc/argv/
  environ の構築、atexit と終了時の標準出力フラッシュまで備えます。
- **SX コールラッパ 651 関数**: 手書きの 23 関数 (`sxglue.s`) と、純正
  SXLIB.L のラッパコードを実測抽出して機械生成し、**原本とバイト単位で
  一致を検証した** 628 関数。生成物 (`libsxglue.a`) はリポジトリに
  含めず、ビルド時に SXLIB.L から生成します。
- **リソース作成手順**: 純正のリソースリンカを使わず、SX アプリ自身が
  リソースマネージャ経由で `.LB` ファイルを書く方式 (`tools/resmake.c`、
  利用側の例 `tools/respic.c`)。
- **純正開発キット Workroom SX-68K のサンプル全 34 件** が本環境で
  ビルドできます (全件エミュレータ (pix68k、SX-WINDOW ver3.1) で
  起動確認済み)。サンプルソース自体は収録しません。

### 取得と生成の仕組み

スケルトンとヘッダ、`SXLIB.L` は、X68000 LIBRARY で無償公開されて
いるキットのアーカイブ (`SXWORK1.LZH` / `SXWORK2.LZH`) から
SHA-256 で照合して取得し、リポジトリには含めません。取得には
curl、patch と、LZH 展開のための python3 + lhafile モジュールが
必要です。

SX コールラッパの生成 (Newlib 経路でサンプルやアプリをビルド
するために必要です。XC ライブラリ経路では不要です):

```sh
samples/build_glue.sh   # SXLIB.L を取得し libsxglue.a を生成
```

`samples/build_sample.sh` は、未生成なら自動でこの手順を実行します。

ラッパには、読める形の単一ファイル形式 (`sxglue2.s`) も生成
できます。各ラッパの引数の渡し方とコール番号が注釈付きで読める
ため、学習や監査に使えます。生成物はリポジトリに含めません。
経緯と範囲の詳細は [docs/SXGLUE2.md](docs/SXGLUE2.md) を参照してください。

```sh
samples/build_sxglue2.sh   # sxglue2.s を生成しバイト一致を検証
```

キットのサンプルの取り込みでは、展開済みのキットをお持ちの場合は
そのツリーを引数で指定することもできます。本プロジェクトの
移植パッチは `samples/patches/` の差分として同梱され、取り込み時に
自動で適用されます (パッチの内容は、元のサンプルが潜在的に持って
いた不具合の修正です)。

```sh
samples/build_sample.sh eventwr   # Newlib 経路。samples/eventwr/eventwr.x が生成される
```

Newlib 経路のスケルトンは `./build.sh newlib` (実体はトップレベルの
Makefile) でビルドし、`skeleton.x` (16,200 バイト) が生成されます。

### 再現性

どちらのビルドも再現性があります。クリーンなチェックアウトから
生成した `skeleton-xc.x` の md5 は `8fbd710c06bf14f1ce6e22c14c3eb7d6`
(Ubuntu、WSL、macOS の CI で一致を確認)、`skeleton.x` の md5 は
`2d8f0a74cd1d150361a24611f7ff662b` です。
ただしこれらの値は elf2x68k の GCC 13.5.0 での確認値で、GCC の版数が
違うと生成コードが変わり md5 は一致しません (WSL の GCC 13.4.0 で
実測)。macOS の Homebrew 版では版数が同じでもツールチェインの
構成差で `skeleton.x` の md5 は一致しませんでした (サイズは一致)。

ホスト側のビルドは Ubuntu 24.04 LTS、WSL2 上の Ubuntu 24.04、
macOS Sonoma (Intel Mac mini) で動作確認しています (スケルトン、
キットサンプル全件、『SX-WINDOW ver.3.1 開発キット』付属 FD の
書籍サンプル全5件がビルドできます)。検証に使った elf2x68k は
上流リリース 20261024 です。CI では `ci/setup_toolchain.sh` が
版数を固定したツールチェーン (SHA-256 照合つき) を用意して
全件ビルドします。macOS 向けには、上流にバイナリ配布が無いため、
本リポジトリのリリース資産 (完成品ツールチェーン、
`toolchain-macos-20261024`) を使う手順もこのスクリプトに
残してあります。

### 既存の elf2x68k 環境との共存と、アンインストール

このツールキットは、お手持ちの elf2x68k へ部品を足すだけです。
`prepare_toolchain.sh` は、elf2x68k 付属の `install-xclib.sh` を
既存の導入先で実行して XC ライブラリ環境を追加します。
`install-xclib.sh` が行うのはファイルの追加のみで、標準配布の
ファイルを上書きしません。追加されたファイルは導入先の
`.elf2x68k-sx-xclib-manifest` に記録されます。既に
XC ライブラリ環境が入っている場合は何も変更しません。
XC 用の specs を指定しなければ Newlib でリンクされ、生成物は
XC 環境の追加前とバイト単位で一致します。

アンインストールは `./uninstall_toolchain.sh ~/m68k-xelf` で、
記録された追加ファイルだけが除去され、導入前の状態に戻ります。
あとはクローンしたリポジトリを消すだけです (シェルの設定
ファイルに `PATH` の行を書いた場合は、その行も消してください)。
取得用に入れた lhafile は `python3 -m pip uninstall lhafile` で
戻せます。

## 既知の制限 (実測、詳細は docs/)

- `system()` (文字列) と spawn 系は、SX では子プロセスが実行されない
  ため常時失敗します (純正 XC 環境でも同じ性質です。落下はしません)。
- Newlib 経路の `clock()` は、SX 起動コード側で `times()` を実装
  しているため動作します (IOCS _ONTIME による経過時間で、CPU 時間の
  内訳は測れないため近似です。標準の libx68k の `times()` は未実装で、
  そのままだと `clock()` は常に -1 を返します)。XC ライブラリ経路の
  `clock()` は純正 XC の実装です。
- 環境変数は SX のタスク環境 (実質 `path` のみ) が前提です。
- 純正デバッガ SDB.X は、SXWIN.X を SXWDB.X として PATH 上に
  置けば起動し、elf2x68k 製バイナリでも関数名ブレーク・
  シンボル付き逆アセンブル・命令単位ステップが使えます。
  ただし elf2x68k の出力には C シンボルと行番号情報が無いため、
  ソース行単位のステップとローカル変数の表示はできません
  (詳細は `docs/DEBUG-NOTES.md`)。
- 目覚まし時計サンプルの music3 連携は全 13 関数を実装済みです
  (常駐 OPMDRV3.X へ IOCS $F0 経由)。Human68k のコマンドラインでは
  発音を録音で確認済みで、SX 文脈で実際にアラームが鳴る場面も
  確認済みです (詳細は `docs/MUSIC-NOTES.md`)。

## ドキュメント

詳細な調査ノートは `docs/` にあります。

- [SCRIPTS.md](docs/SCRIPTS.md) — ビルドスクリプトが実行するコマンドと安全確認の全容
- [SXSTART-NOTES.md](docs/SXSTART-NOTES.md) — 起動コードの設計とタスク化モデルの実測
- [SXCALL-NOTES.md](docs/SXCALL-NOTES.md) — SX 呼び出し規約と SXLIB.L の抽出
- [RESOURCE-NOTES.md](docs/RESOURCE-NOTES.md) — `.LB` リソースファイルの形式と作成手順
- [CLIB-NOTES.md](docs/CLIB-NOTES.md) — SX タスク文脈での C ライブラリの挙動
- [DEBUG-NOTES.md](docs/DEBUG-NOTES.md) — デバッガの検討 (純正 SDB.X、ix68k MCP、gdbserver-x68k)
- [SCD-NOTES.md](docs/SCD-NOTES.md) — SCD デバッグ情報の形式と DWARF 変換の試作
- [BOOK-NOTES.md](docs/BOOK-NOTES.md) — 参照した SX-WINDOW 書籍の調査
- [CMAG-SAMPLES.md](docs/CMAG-SAMPLES.md) — C MAGAZINE 連載サンプルのビルドと起動 (スクリーンショット付き)
- [MUSIC-NOTES.md](docs/MUSIC-NOTES.md) — music3 ライブラリと OPMDRV3.X のインターフェース仕様

## ライセンスと由来

本プロジェクトは SX-WINDOW 開発キットのソフトウェアを解析・改変した
成果物であり、キットの許諾条件 (無償配布のみ、ソースコードと
オブジェクトコードの同時配布、許諾文書の添付、著作権表示の保持) に
従って配布します。許諾文書 (日本語、Shift_JIS) は
`docs/SX-LICENSE.txt` にあります。どのファイルがキット由来で、
どれが本プロジェクトの成果物かは `NOTICE.md` を参照してください。
オリジナルソフトウェアの権利者は許諾文書に記載のとおり、シャープ、ハドソン、
計測技研、アクセス、アイエヌシーです。

## 謝辞

本プロジェクトの開発にあたり、ビルド、エミュレータでの検証、ドキュメント整備の支援に Meta のパーソナル AI エージェント Muse を無料プランの範囲で利用しました。ここに感謝します。

パーソナルエージェントに興味があれば、こちらから Muse を試せます： https://muse.ai/join （参加後48時間以内に「設定」のコード入力で **RARMB6** を使うと、あなたと私の両方にボーナストークンが付きます）
