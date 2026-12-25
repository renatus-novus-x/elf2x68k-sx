# CMAG-SAMPLES — C MAGAZINE 連載サンプルのビルドと起動

検証日: 2026-12-25〜26。『月刊C MAGAZINE』連載
「X68k活用講座 SX-WINDOWプログラミング」(吉野智興、
1993年11月号〜1995年10月号、全24回) の付録FD収録サンプルを
本環境でビルドし、SX-WINDOW ver3.1 上で起動した記録である。
スクリーンショットは撮影したままの解像度 (768×512) で掲載する。

## 位置づけ

連載サンプルは、純正開発キット Workroom SX-68K のサンプル
(ギャラリー掲載の34件) とは別系統である。キット側に無い経路
(連載ヘッダ経由の SX コール宣言、common/remote キーワード、
A0 戻り値の使い方、TSRefer マクロ、リソースファイル利用) を
踏むため、追加の回帰・検証セットとして使える。

ソースのある対象は改版の重複を含めて25件で、内訳は
SX アプリ17本、意図的なリンクエラー例1本、コンソール用
ベンチマーク1組、単体では完結しない断片6本である。
SX アプリ17本は全てビルド成功した。

## ビルド方式

連載サンプルは XGCC の `-SX` オプション前提で、独自ヘッダと
自前スタートアップを使う。本環境では適応層 (shim) を用意し、
**サンプル本体のソースは無変更**で Newlib 経路に載せた
(FILECUT の潜在バグ修正1行を除く。下記参照)。適応の中身は
次のとおり。

- SXCALL キーワードの無効化
- A0 で結果を返す SX コールの戻り値を `_SXCALLPtr` へ捕捉する
  マクロ (グルーは A0 を D0 に移して返すため)。TSRefer 系
  マクロが内部で使う `_TSRscGet3` 等も含む
- XGCC 拡張の記憶域キーワード common / remote の無効化
  (意味は通常変数に退化する)
- HAS 形式の asm ブロック (ヒープ/スタックサイズ宣言) の
  除去と、asm 内16進表記の変換
- グルー名との差異のエイリアス、XC doslib 名の写像
- グルーに無い SX コール2件 (RMRscGet、MMChPtrNew) の直接実装

ツールチェーン・グルー層側の不足はこの2コールのみで、
サンプル側の不具合に起因するビルド失敗は無かった。

## サンプル一覧

### 1993年12月号

**TEST** — 「サンプルプログラムです」ダイアログを表示する最小例。

![TEST](screenshots/cmag/test.png)

### 1994年1月号

**WSAMPLE0〜3** — ウインドウを開いて閉じるだけの4段階の例。
開いた直後に自ら閉じるため、撮影は表示中の瞬間を捉えたもの。

![WSAMPLE0](screenshots/cmag/wsample0.png)

![WSAMPLE1](screenshots/cmag/wsample1.png)

![WSAMPLE2](screenshots/cmag/wsample2.png)

![WSAMPLE3](screenshots/cmag/wsample3.png)

### 1994年2月号

**SAMPLE** — 「Cマガ・てすとA」ウインドウを開く。

![SAMPLE](screenshots/cmag/sample9402.png)

### 1994年3月号

**SXPERF** — 相対CPU速度を表示する (対 X68000 10MHz)。

![SXPERF 1994年3月号](screenshots/cmag/sxperf9403.png)

### 1994年4月号

**FOO** — 空の main のみで画面は無い (スクリーンショットなし)。

**OLDPERF** — SXPERF の旧版。

![OLDPERF](screenshots/cmag/oldperf.png)

### 1994年5月号

**SXPERF (改版)** — ウインドウ2つの版。

![SXPERF 1994年5月号](screenshots/cmag/sxperf9405.png)

### 1994年6月号・7月号

**SXCLMATN** — セルオートマトンの描画。

![SXCLMATN 1994年6月号](screenshots/cmag/sxclmatn9406.png)

![SXCLMATN 1994年7月号](screenshots/cmag/sxclmatn9407.png)

### 1995年4月号〜10月号

**FILECUT** — ファイル分割ユーティリティ。リソースファイル
(.LB) からウインドウとメニューを開く。1995年4月号版は
ウインドウの骨格のみで、5月号以降「File Cutter Ver 1.00」の
形になる。

![FILECUT 1995年4月号](screenshots/cmag/filecut9504.png)

![FILECUT 1995年5月号](screenshots/cmag/filecut9505.png)

![FILECUT 1995年6月号](screenshots/cmag/filecut9506.png)

![FILECUT 1995年7月号](screenshots/cmag/filecut9507.png)

![FILECUT 1995年10月号](screenshots/cmag/filecut9510.png)

## FILECUT の潜在バグと修正

1995年10月号版 FILECUT には、サンプル側の潜在バグがある。
仕事の無い状態で `DoMyJobs` が戻り値を返さずに関数末尾へ
落ちるため、イベントループ側の判定が不定値になる。-O2 では
非0になり、ウインドウ描画後すぐに終了する。当時の XGCC では
偶然0が返っていたとみられる。

修正は関数末尾への `return 0;` の1行追加である。これを当てた
版は常駐し、付録FD収録の純正 FILECUT.X とピクセル単位で
同一の画面になる (上記1995年10月号のスクリーンショット)。
回帰セットとして使う場合は、この1行を潜在バグ修正として
明記して当てる。

なお、調査の過程では shim 側の不足 (TSRefer 系マクロが使う
`_TSRscGet3` 等の A0 戻り値捕捉の漏れ) も見つかり、
「リソースがみつかりません」の原因になっていた。これは
適応層の範囲の問題で、本環境の起動コード・グルー層への
変更は不要である。

## 未確認

- ファイル選択など、ウインドウ表示より先の操作
- 実機での動作
