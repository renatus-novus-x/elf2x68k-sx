# CLIB-NOTES — C ライブラリの SX 文脈での検証結果

検証日: 2026-11-27。elf2x68k の C ライブラリ (newlib + libx68k) が
SX タスク文脈 (sxstart.s v3 + sxinit.c、ヒープは SX MM 経由) で
どこまで動くかを実測した記録。

## 検証方法

- テストプログラム: b/clib/clibt1.c 〜 clibt6.c。ビルドは
  b/build_clib.sh (スタンドアロン main、B3 の build_app.sh + -lm) と
  b/build_v3.sh (clibt6 のみ testskel ハーネス)。
- 実行: VM pix68k ヘッドレス + スタートアップ登録方式
  (b/run_clib.sh、sx-test2.xdf の SKELETON.X を差し替え)。
  終了型テストは終了後の SX コンソール画面に printf 出力を撮影
  (B3 の方式)、clibt6 は動作中のウィンドウタイトルに結果を表示。
- 撮影: shots-vm/clib/ (clibt1-f7200、clibt2-f7200 (読取専用時の
  ダイアログ)、clibt2w-f7200、clibt3-f7200、clibt4-f7200、
  clibt5-f7200、clibt6-f7200)。
- 注意: ファイル書込みの検証には書込み可能なイメージが要る
  (run_clib.sh は --read-only を付けない。イメージは /tmp の複製)。

## 機能群別の結果

凡例: ○ = 動作、△ = 制限付き、× = 不可。

| 機能群 | 結果 | 実測内容 |
|---|---|---|
| 文字列・メモリ操作 | ○ | STR 12/12。strcpy/strcat/strlen/strcmp/strncmp/strchr/strrchr/strstr/strncpy/memcpy/memmove (重なり含む)/memset/memcmp/strcasecmp/strncasecmp 全て正常 |
| ctype | ○ | CTYPE 6/6。isdigit/isalpha/isupper/islower/isspace/isxdigit/isprint/iscntrl/toupper/tolower |
| 数値変換・書式 | ○ | CONV 11/11。atoi/atol/atof/strtol (16/2進)/strtoul/strtod、sprintf の %d %5d %-5d %x %X %o %c %s %% %f %.2f %e %g、snprintf の切捨て (戻り値=必要長)、sscanf |
| ユーティリティ | ○ | UTIL 7/7。qsort、bsearch、abs/labs、div、rand/srand (srand(42) で再現性あり、初回値 2104627054) |
| 数学 (-lm) | ○ | MATH 5/5。sqrt/sin/cos/log/exp/pow/floor/ceil、精度も正常 |
| ファイル入出力 | ○ | 下記詳細。全項目動作 |
| ディレクトリ操作 | ○ | mkdir/opendir/readdir/closedir/rmdir/getcwd 全て動作 |
| malloc/free | ○ (△注記) | 下記詳細。破壊なし、ただし断片化で稀に NULL |
| 時刻 | △ | time/localtime/gmtime/ctime は動作 (JST=+9)。clock() は -1 を返す (下記) |
| 環境変数 | △ | getenv は動作するが、SX のタスク環境エリアには変数が path の1件のみ (下記) |
| exit/atexit | ○ | B3 実証済み。本検証の全テストも exit() 経由の終了時フラッシュで出力が残った |
| printf (GUI 併用時) | ○ | 下記詳細 |
| system() | × | 呼び出すとシステムエラー1で SX ごと落下 (下記) |
| stdin からの読取り | 未検証 | 対話入力が必要なため未実測 (「未検証範囲」参照) |

## 詳細

### ファイル入出力 (clibt2、shots-vm/clib/clibt2w-f7200.png)

- 相対パス "CLIBT.TXT" への fopen("wb") → fwrite 1000 バイト →
  fclose = 0 → fopen("rb") → ftell (SEEK_END) = 1000 → fread 1000
  バイト → パターン照合一致。テキストモードも fputs/fprintf/fgets
  で3行とも正常。
- 絶対パス "A:\\CLIBA.TXT" の作成・削除も正常。rename、remove
  とも戻り値 0。
- 存在しないファイルの fopen は NULL を返し errno = 2 (ENOENT)。
- mkdir("CLIBDIR") = 0、opendir(".") で 10 エントリを列挙でき
  SKELETON.X も見つかる。rmdir = 0。getcwd は "A:/" を返す
  (newlib 流の '/' 区切り)。
- **読取専用メディアへの書込み**は、fopen の時点で Human68k の
  クリティカルエラーダイアログ (「プロテクトされています…
  中止<A> 再実行<R> 無視<I>」) が出て処理が止まる
  (clibt2-f7200.png)。これは DOS 経路が生きている証拠でもあるが、
  ヘッドレス/無人ではキー応答できないため、SX アプリ側は書込み
  失敗をダイアログ任せにせず事前確認するのが安全。
- B2 期の観測 (「SX 文脈では DOS _CREATE でファイルが作れない」)
  はタスク採用「前」の文脈の話で、採用後のタスク文脈では作成・
  書込みとも正常であることを本検証で更新する。
- 日本語ファイル名はサンプル検証 (cash/chart の 小遣い帳.DAT) で
  CP932 のまま読み書きできることが実証済み。本検証でも再確認は
  していない。

### malloc (clibt3、ヒープ 256KB 指定)

- 200 サイクル × 48 ブロック (16〜1515 バイト) の確保・書込み・
  照合・半数 free・残り realloc 拡大を繰り返し、データ破壊 0 件。
- calloc のゼロ初期化、free(NULL)、malloc(0) (ポインタを返す)、
  200KB の単一ブロック確保と照合も正常。
- 注記: 全サイクル通算で確保失敗 (NULL) が 10 件あった。ヒープは
  SX MM から得た固定長アリーナで sbrk による拡張ができないため、
  断片化が進むと収まるはずの総量でも NULL が返ることがある。
  これは SX 固有の障害ではなく「固定ヒープ上の newlib malloc」
  の性質で、NULL チェック前提のコードなら実用上の問題はない。

### 時刻 (clibt4)

- time() は正しいエポック値を返し、localtime は JST (GMT+9) で
  2026-11-27 08:33:06、gmtime は同 23:33:06 (前日)、ctime も正常。
  ゲスト RTC は UTC で保持され、libx68k の localtime が +9 時間を
  加える形 (TZ 環境変数は SX 環境に無いが JST 固定で実用上問題
  なし)。
- **clock() は -1 を返す** (実測)。libx68k 側でクロック源が
  実装されていない/取得できないための戻り値で、経過時間計測に
  clock() は使えない。代替は SX 側の時刻コールか IOCS の時刻
  取得を直接使うこと。

### 環境変数 (clibt4)

- environ[] は sxinit.c がタスク環境エリアから構築し、getenv は
  正常に引ける。ただしこの SX 起動構成では環境エリアに変数が
  **path の1件のみ** (値 = A:\;A:\SHELL;A:\SYS;B:\... という
  SXWIN.ENV 由来の検索パス)。PATH (大文字) や comspec は存在
  せず NULL。DOS の COMMAND.X 文脈と違い、SX タスクの環境は
  シェルが用意した最小構成である点に注意。

### printf の GUI 併用 (clibt6、shots-vm/clib/clibt6-f7200.png)

- ウィンドウを開いてイベントループを回す GUI タスクの中で
  printf → 戻り値 33 (文字数どおり)、fflush → 0、fopen/fwrite
  → 5 バイト書込み成功、malloc 32KB の照合も正常。
- printf の出力先は SX のフルスクリーンコンソール面で、出力は
  デスクトップ表示中でも画面上端にそのまま現れる (撮影では
  1行目が画面最上部に見える)。ウィンドウやデスクトップの
  動作を妨げはしないが、見た目を気にするアプリでは標準出力
  への書き出しはデバッグ用途に限るのが無難。

### system() (clibt5、shots-vm/clib/clibt5-f7200.png)

- **不可**。system(NULL) の呼び出しで **システムエラー1
  (SR=$0000: PC=$000EA10C、カーネル領域) が発生し、リセットが
  必要**な状態になった。system("DIR") には到達していない。
- 切り分け: libx68k の system() は DOS のプロセス起動 (_EXEC)
  とコマンドシェルの存在を前提にする実装で、SX タスク文脈
  (採用済みタスク・シェル不在) とは両立しない。SX 文脈で別
  プログラムを起動したい場合は、DOS _EXEC ではなく SX の
  タスク起動コール (TS 系) を使うのが本来の経路。
  spawn/exec 系も同根 (DOS プロセスモデル前提) と考えられ、
  本検証では system() の落下をもって同系は不可と判断し、
  個別の落下実験は行っていない。

## 未検証範囲

- stdin からの対話的読取り (getchar/fgets(stdin)): ヘッドレス
  環境では入力を与えられないため未実測。stdout がコンソール面
  に出ることは確認済みなので、入力も同コンソールから取られる
  可能性が高いが、断定はしない。
- B: 以降のドライブ (本検証イメージは A: のみ)、ネットワーク
  ドライブ、長いファイル名 (Human68k ロングネーム) の C 標準
  関数経由の扱い。
- setjmp/longjmp、signal: 本検証の対象外 (サンプル34件の動作
  実績の範囲では問題は出ていない)。

## まとめ

DOS 前提で作られた elf2x68k の C ライブラリは、SX タスク文脈
でも大半がそのまま動く。実用上の注意は3点に集約される:
(1) system()/spawn 系は呼ぶとシステムごと落ちるので使わない、
(2) clock() は -1 を返すので経過時間計測に使わない、
(3) 環境変数は path のみで DOS 文脈の前提を持ち込まない。
ファイル入出力と malloc が採用後文脈で完全に動くため、
通常の SX アプリケーション開発で C ライブラリが障害になる
場面はほぼないと考えられる。
