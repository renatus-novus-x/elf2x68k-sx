# スクリプトの中身

このリポジトリのビルドはシェルスクリプトを入口にしていますが、
スクリプトが隠している処理はありません。この文書では、
ビルドスクリプトが実際に実行しているコマンドと、スクリプトが
コマンドの外側で追加している安全確認をすべて開示します。
スクリプトを使わず、ここに書いたコマンドをそのまま手で打っても
同じ生成物が得られます (スケルトンについては両経路とも、
生成物がバイト単位で一致することを確認しています)。

## 切り替えの実体は specs

Newlib と XC の切り替えは、elf2x68k 自身の specs の仕組みを
そのまま使っています。このリポジトリ独自の切り替え機構は
ありません。

- Newlib 経路: `-specs` を指定しません (elf2x68k の既定が
  Newlib です)。
- XC ライブラリ経路: `-specs=xc.sjis.floateml.specs` を渡します。
  ライブラリの選択はすべて、この specs ファイルが行います。

XC ライブラリ環境は既存の elf2x68k へ追加される
(`prepare_toolchain.sh`、追加分は記録され
`uninstall_toolchain.sh` で除去できる)。

## スケルトンのビルドと等価な素のコマンド

### Newlib 経路 (Makefile、`./build.sh newlib`)

前提: `samples/fetch_sources.sh` で素材を取得済みであること、
接着層の生成 (`samples/build_glue.sh`) で `sxglue.s` が
生成済みであること。

```sh
CFLAGS="-Wall -O2 -g -finput-charset=cp932 -fexec-charset=cp932 \
        -D_VARLEN=0 -Iinclude -Wno-unused"
for f in sxstart.s sxinit.c skeleton.c sxglue.s sxabort.c sxtimes.c; do
  m68k-xelf-gcc $CFLAGS -c -o ${f%.*}.o $f
done
m68k-xelf-gcc -nostartfiles -Wl,-T,x68k-sx.ld -o skeleton.x \
  sxstart.o sxinit.o skeleton.o sxglue.o sxabort.o sxtimes.o
```

### XC ライブラリ経路 (`samples/build_skeleton_xc.sh`、`./build.sh`)

前提: XC 環境のツールチェーンが `PATH` の先頭にあること、
素材を取得済みであること。`.sxkit/xc/` の中身 (純正 `__MAINR.O`
を ELF へ変換した `mainr.o` と、SXLIB.L を変換した `libsx.a`) は
`samples/prepare_xc_kit.sh` が用意します。

```sh
SPECS="-specs=xc.sjis.floateml.specs"
m68k-xelf-gcc $SPECS -O2 -w -Iinclude -I. -c -o skeleton.o skeleton.c
m68k-xelf-gcc $SPECS -o skeleton-xc.x \
  .sxkit/xc/mainr.o skeleton.o .sxkit/xc/libsx.a -ldos -liocs -lbas
```

## サンプルのビルド

`samples/build_sample.sh` (Newlib) と
`samples/build_sample_xc.sh` (XC) も同じ形で、違いは次の点だけです。

- 対象がスケルトンではなく、各サンプルの `src/*.c` 全件になる。
- Newlib 経路では互換ヘッダ (`samples/compat/`) を追加で読み、
  互換層 `sxcompat.o` と数学ライブラリ (`-lm`) を追加でリンクする。
  リンクには生成済みの `libsxglue.a` も使う。
- XC 経路では互換ヘッダは使わず、`compat.h` だけを強制
  インクルードする (XC 環境が doslib.h 等を自前で持つため)。
- `samples/build_all.sh` は、この2つのスクリプトを取り込まれた
  全サンプルについて順に呼ぶだけのラッパーです。

## SX 固有の追加分

specs によるライブラリ選択の外側で、このリポジトリが
リンクに足しているものの一覧です。

| 追加分 | 経路 | 役割 |
|---|---|---|
| `sxstart.o` (`sxstart.s`) | Newlib | Xcmdhead と、カーネルの起動・採用を行う起動コード。標準の起動オブジェクトの代わりに入る (`-nostartfiles`) |
| `sxinit.o` (`sxinit.c`) | Newlib | タスク側の初期化。SX のメモリ管理によるヒープとスタックの確保、引数と環境の構築 |
| `sxglue.o` / `libsxglue.a` | Newlib | SX コールのラッパ。SXLIB.L から生成し、バイト単位で照合する (生成物は同梱しない) |
| `sxabort.o` (`sxabort.c`) | Newlib | SX 文脈向けの `abort()` |
| `sxtimes.o` (`sxtimes.c`) | Newlib | `times()` の実装。Newlib の `clock()` を動作させるために起動コード側で用意する |
| `x68k-sx.ld` | Newlib | SX 用リンカスクリプト (カーネル名を置く `.data.sxkernel` 節の配置など) |
| `mainr.o` | XC | 純正の起動部品 `__MAINR.O` を ELF へ変換したもの |
| `libsx.a` | XC | SXLIB.L を ELF へ変換したもの |

XC 経路で純正の起動部品を使うのは、純正と同じ起動が
そのまま得られるためです。Newlib 経路では elf2x68k の
標準起動が SX のタスク化に対応していないため、
`__MAINR.O` の振る舞いを実測で再現した `sxstart.s` を
使います (詳細は [SXSTART-NOTES.md](SXSTART-NOTES.md))。

## スクリプトが追加で行うこと

ビルドそのもの以外に、スクリプトが行っているのは次の
安全確認と報告だけです。どれも、失敗の切り分けを楽にする
ためのもので、ビルド結果そのものには影響しません。

- 素材の取得確認: `skeleton.c` と `include/` が無い状態で
  ビルドを始めると、何を実行すればよいかを表示して止まる。
- XC specs の事前確認: XC 経路では、小さなプログラムを
  specs つきでコンパイルできるか先に試す。`PATH` が XC 環境
  でないツールチェーンを指していると、リンクの段ではなく
  ここで理由つきで止まる。
- 接着層の自動生成: `libsxglue.a` が無ければ
  `samples/build_glue.sh` を自動で実行する。
- XC キットの自動用意: `.sxkit/xc/` が無ければ
  `samples/prepare_xc_kit.sh` を自動で実行する。
- 生成物の報告: 生成した `.x` のヘッダ (text / data / bss の
  サイズ)、ファイルサイズ、md5 を表示する。

## 取得・用意系のスクリプト

- `samples/fetch_sources.sh` / `samples/fetch_kit.sh` /
  `samples/fetch_sxlib.sh`: X68000 LIBRARY の配布物
  (Workroom SX-68K 開発キット等) をダウンロードし、SHA-256 で
  照合して展開する (LZH の展開に lhafile を使う)。
- `samples/import_samples.sh`: 展開済みのキットから
  サンプルを取り込む。取り込み時に
  `samples/patches/` のパッチ (5件、キットサンプルの
  潜在バグ修正) を当てる。
- `prepare_toolchain.sh`: 導入済みの elf2x68k へ
  `install-xclib.sh` で XC ライブラリ環境を追加し、追加した
  ファイルを `.elf2x68k-sx-xclib-manifest` に記録する。
  既に XC 環境がある場合は何もしない。
- `uninstall_toolchain.sh`: 記録された追加ファイルだけを
  除去し、導入前の状態に戻す。
- `ci/setup_toolchain.sh`: CI 用。版数を固定した
  ツールチェーン一式をダウンロード (SHA-256 照合つき) して
  用意する。macOS 向けには本リポジトリのリリース資産
  (完成品ツールチェーン) を使う分岐もここにある。
