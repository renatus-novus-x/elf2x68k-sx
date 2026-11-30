# CLIB-NOTES — C ライブラリの SX 文脈での検証結果

検証日: 2026-11-27。elf2x68k の C ライブラリ (newlib + libx68k) が
SX タスク文脈 (sxstart.s v3 + sxinit.c、ヒープは SX MM 経由) で
どこまで動くかを実測した記録。

## 検証方法

- テストプログラム: tools/clibt1.c 〜 clibt6.c。ビルドは
  スタンドアロン main 形式 (clibt6 のみウィンドウ表示ハーネス)。
- 実行: pix68k ヘッドレス + スタートアップ登録方式
  (テストバイナリを SKELETON.X として登録)。
  終了型テストは終了後の SX コンソール画面に printf 出力を表示し、
  clibt6 は動作中のウィンドウタイトルに結果を表示。
- 注意: ファイル書込みの検証には書込み可能なディスクイメージが要る。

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
| 時刻 | △ | time/localtime/gmtime/ctime は動作 (JST=+9)。clock() は libx68k に times() を実装した環境では動作する (下記。標準の libx68k では -1) |
| 環境変数 | △ | getenv は動作するが、SX のタスク環境エリアには変数が path の1件のみ (下記) |
| exit/atexit | ○ | 実証済み。本検証の全テストも exit() 経由の終了時フラッシュで出力が残った |
| printf (GUI 併用時) | ○ | 下記詳細 |
| system() | △ | system(NULL) は libx68k 修正前は落下、修正後は -1。system(文字列) は落下しないが子が実行されず常時失敗 (下記) |
| stdin からの読取り | 未検証 | 対話入力が必要なため未実測 (「未検証範囲」参照) |

## 詳細

### ファイル入出力 (clibt2)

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
  これは DOS 経路が生きている証拠でもあるが、
  ヘッドレス/無人ではキー応答できないため、SX アプリ側は書込み
  失敗をダイアログ任せにせず事前確認するのが安全。
- 初期の観測 (「SX 文脈では DOS _CREATE でファイルが作れない」)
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
- **clock() は、当初の実測では -1 を返した**。原因は SX 固有
  の制限ではなく、libx68k の times() が未実装 (ENOSYS スタブ)
  だったことで、newlib の clock() は DOS 文脈でも -1 になる
  (2026-11-28 特定)。libx68k に IOCS _ONTIME 方式で times()
  を実装したところ、SX タスク内でも clock() がタスク開始から
  の経過時間を返すようになった (起点は sxinit.c が
  __crt1_startup と同じ位置で __ontime を記録して揃える)。
  なおプロセスの CPU 時間は Human68k では測れないため、
  tms の utime には経過実時間を入れる近似である (純正 XC の
  clock() も _ONTIME 差分の経過時間方式で同等)。

### 環境変数 (clibt4)

- environ[] は sxinit.c がタスク環境エリアから構築し、getenv は
  正常に引ける。ただしこの SX 起動構成では環境エリアに変数が
  **path の1件のみ** (値 = A:\;A:\SHELL;A:\SYS;B:\... という
  SXWIN.ENV 由来の検索パス)。PATH (大文字) や comspec は存在
  せず NULL。DOS の COMMAND.X 文脈と違い、SX タスクの環境は
  シェルが用意した最小構成である点に注意。

### printf の GUI 併用 (clibt6)

- ウィンドウを開いてイベントループを回す GUI タスクの中で
  printf → 戻り値 33 (文字数どおり)、fflush → 0、fopen/fwrite
  → 5 バイト書込み成功、malloc 32KB の照合も正常。
- printf の出力先は SX のフルスクリーンコンソール面で、出力は
  デスクトップ表示中でも画面上端にそのまま現れる。ウィンドウやデスクトップの
  動作を妨げはしないが、見た目を気にするアプリでは標準出力
  への書き出しはデバッグ用途に限るのが無難。

### system() (clibt5、2026-11-28 訂正)

- 当初の実測では system(NULL) の呼び出しで **システムエラー1
  (SR=$0000: PC=$000EA10C、カーネル領域) が発生し、リセットが
  必要**な状態になった。後の切り分けで、落下するのは
  system(NULL) のみと判明した。原因は SX 固有の制限ではなく、
  libx68k の _system() が NULL チェックなしに strlen(NULL) を
  呼ぶ不具合で、番地0の読み取りがバスエラーになり、SX 文脈
  ではシステムエラーに拡大したもの (DOS 文脈ではプログラム
  が死ぬだけ)。libx68k 側で NULL の場合は -1 を返すよう
  修正済み (純正 XC の実測値 -1 と一致)。
- system("DIR") のような文字列形式は**落下しない**。DOS _EXEC
  で子はロードされるが実行されず、system() は -1 を返す。
  これは純正 XC 環境でも同一に観測される SX 側の性質で、
  起動コードや libx68k の問題ではない。spawn/exec 系も落下は
  せず、libx68k の _execve が未実装スタブのためエラー戻りに
  なる。SX 文脈で別タスクを起動したい場合は、DOS _EXEC では
  なく SX のタスク起動コール (TS 系) を使うのが本来の経路で
  ある点は変わらない。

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
(1) system()/spawn 系は SX では子が実行されず常時失敗する
    (落下はしない。system(NULL) の落下は libx68k の不具合で
    修正済み)、
(2) clock() は libx68k に times() を実装した環境では経過時間
    計測に使える (標準の libx68k では -1 を返す)、
(3) 環境変数は path のみで DOS 文脈の前提を持ち込まない。
ファイル入出力と malloc が採用後文脈で完全に動くため、
通常の SX アプリケーション開発で C ライブラリが障害になる
場面はほぼないと考えられる。
