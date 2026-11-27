# SX コール呼び出し規約ノート (B案・段階1)

確定方法: A案でビルドした SKELETON.X (SXLIB.L を静的リンク済み) のシンボル表から
ラッパ関数のアドレスを引き、テキスト部を m68k-xelf-objdump で逆アセンブルして
呼び出し側 (SKELETON 本体) とラッパ側を対応付けた。
「実測」と書いたものは逆アセンブルで直接確認した事実、「推定」は解釈である。

## 1. 全体構造 (実測)
- C API (SXVer, TSEventAvail 等) の実体は SXLIB.L 内の小さなラッパ関数。
- ラッパは引数をスタックに詰め直してから、Aライン命令 (68000 の Line-A,
  ワード値 $A0xx〜$A4xx) を **1ワードだけ** 実行する。番号表は
  extracted/work1/INCLUDE/SXCALL.MAC (例: __SXVer=$A3E9, __TSEventAvail=$A357,
  __WMOpen=$A1F9, __GMSetGraph=$A131, __EMLStill=$A0AA)。
- SX システムはスタック上の (詰め直された) 引数を読み、レジスタで結果を返す。
  Aライン実行後、引数の詰め直し分はラッパ側が掃除する。

## 2. C 側 ABI (Mariko GCC, 呼び出し側・実測)
- 引数は右から左へ push。各引数は int/long/ポインタとも 4バイト枠 (pea / movel)。
  呼び出し側が掃除する (addq #8,%sp 等)。
- LPoint は `typedef long LPoint` (SXDEF2.H) なので 4バイト値渡し。
  _LASCII は `unsigned char[256]` の配列型で、関数引数ではポインタに化ける。
- 戻り値は D0。SXVer の戻りは呼び出し側で `andl #0xffff` され int として使われる。

## 3. ラッパ→SX の詰め直し規約 (実測・最重要)
ラッパは C の 4バイト枠を **型の実サイズに詰めて** 再度右→左へ push する:
- int / BOOLEAN / short → **2バイト** (movew, C 枠の sp+6 等の下位ワードを読む)
- long / ポインタ / LPoint → **4バイト** (movel)
詰めた合計バイト数は API ごとに固定で、Aライン後にラッパが
`addq #n,%sp` / `lea %sp@(n),%sp` で掃除する (WMOpen/WMFind は link フレームの
unlk が実質掃除する)。

実測例:
| API | プロトタイプ | 詰め直し (右→左) | Aライン | 掃除 | 戻り |
|---|---|---|---|---|---|
| SXVer | int SXVer(void) | なし | $A3E9 | 0 | D0 |
| EMLStill | BOOLEAN EMLStill(void) | なし | $A0AA | 0 | D0 |
| TSGetID | int TSGetID(void) | なし | $A360 | 0 | D0 |
| TSGetWindowPos | LPoint TSGetWindowPos(void) | なし | $A35E | 0 | D0 (LPoint) |
| GMSetGraph | int GMSetGraph(Graph*) | ptr 4B | $A131 | 4 | D0 |
| GMForeColor | int GMForeColor(int) | int 2B | $A147 | 2 | D0 |
| GMBackColor | int GMBackColor(int) | int 2B | $A148 | 2 | D0 |
| WMShow/WMSelect/WMUpdate/WMUpdtOver/WMDispose | int WMx(Window*) | ptr 4B | $A207/$A1FE/$A20D/$A20E/$A1FC | 4 | D0 |
| TSEventAvail | int TSEventAvail(int, TsEvent*) | ptr 4B, int 2B | $A357 | 6 | D0 + abort検査 |
| TSSendMes | (int, TsEvent*) | ptr 4B, int 2B | $A418 | 6 | D0 + abort検査 |
| TSCommunicate | int TSCommunicate(int, TsEvent*, int) | int 2B, ptr 4B, int 2B | $A35F | 8 | D0 + abort検査 |
| TSGetTdb | int TSGetTdb(Task*, int) | int 2B, ptr 4B | $A35B | 6 | D0 |
| DMError | int DMError(int, const char*) | ptr 4B, int 2B | $A2F6 | 6 | D0 |
| TSErrDialogN | int TSErrDialogN(int, const char*) | ptr 4B, int 2B | $A443 | 6 | D0 |
| GMSlideRect | int GMSlideRect(Rect*, LPoint) | LPoint 4B, ptr 4B | $A152 | 8 | D0 |
| SXCallWindM | int SXCallWindM(Window*, TsEvent*) | ptr 4B, ptr 4B | $A3A2 | 8 | D0 |
| WMOpen | Window* WMOpen(Window*, Rect*, const _LASCII, BOOLEAN, int, Window*, BOOLEAN, long) | long 4B, BOOLEAN 2B, ptr 4B, int 2B, BOOLEAN 2B, _LASCII ptr 4B, Rect* 4B, Window* 4B | $A1F9 | link枠 | **A0→D0** |
| WMFind | int WMFind(LPoint, Window**) | LPoint 4B のみ | $A1FD | link枠 | D0。**A0 を *第2引数 に格納** (第2引数は SX へ渡らない) |
| TSTakeParam | int TSTakeParam(const _LASCII, Rect*, char*, int, char**, char**) | long/word 混在で再 push | $A3EA | 18 (注) | D0。後処理あり (下記) |

注 (実測だが解釈未完): TSTakeParam は再 push 合計 22B に対し掃除が 18B で、
4B 分は SX 側が消費/返却する分とみられる。また呼び出し後に第6引数 (char**)
が非 NULL なら A0 をそこへ格納する後処理がある (WMFind と同型のパターン)。

## 4. 戻り値の規則 (実測)
- 整数/真偽/LPoint: D0。
- ポインタを返す API (WMOpen): SX は A0 で返し、ラッパが `movel %a0,%d0` する。
- 出力ポインタ引数が「SX に渡されず、A0 の受け先」になる API がある (WMFind,
  TSTakeParam の第6引数)。プロトタイプだけ見ると入力に見えるので要注意。
- ラッパ自身は D0/A0 以外のレジスタを (TSSetAbort 等の例外を除き) 触らない。
  SX システム側がどのレジスタを壊すかは未実測 (推定: 少なくともラッパは
  保存していないので、呼び出し側は D0/A0 以外は保持されると SXLIB は仮定している)。

## 5. abort 検査付きラッパ (実測)
- TSEventAvail / TSSendMes / TSCommunicate は Aライン後、
  `cmpw #-8194,%d0` (=$DFFE) を行い、等しければ TSAbort(D0) を呼ぶ。
  $DFFE の意味づけ (アボート要求コード) は推定。
- __main (起動コード) も SXVer 直後など要所で同じ $DFFE 検査をしている。

## 6. TSSetAbort / TSAbort (実測・SXLIB 内の高水準処理)
- TSSetAbort は単純ラッパではない。まず TSGetTdb(静的バッファ, -1) を呼び、
  静的ポインタ経由で辿ったタスクDB構造体の +12 にハンドラ関数ポインタ、
  +16 に第2引数 (ユーザデータ long) を書き込み、旧ハンドラを D0 で返す。
- TSAbort(code) は登録ハンドラを (ユーザデータ, code) で呼び、その後
  コマンドライン再解析などの再起動処理を含む大きな処理 (364バイト)。
  → B案グルーでは「ハンドラ+ユーザデータを自前静的変数に保持し、
    TSAbort はハンドラがあれば呼ぶ、なければ exit 相当」という
    **意味的近似**に留める。SX システム側がタスクDB +12/+16 を直接参照する
    場面があるかは未確認で、実動時の差分リスクとして残る。

## 7. 起動コード (__main / __MAINR) が担っていたこと (実測・0x488〜)
A案 .X の entry 0x488 の __main を読んだ結果:
1. スタック設定、コマンドライン文字列の複写と解析 (argv 化)。
2. DOS _EXEC ($FF4A) で `_sxkernelcomm` 文字列 ("sxkernel.x", データ先頭
   0x12e8 に配置) を起動試行 → **SX が常駐していない場合の SX カーネル自動起動**。
3. SXVer ($A3E9) を直接呼び、バージョン検査 (cmpw #266 = $010A と比較) と
   エラー時のダイアログ ($A41E 系) 表示。
4. A5 をグローバルベースとして設定 (LIBC の a5 相対 globals)、
   _STACK_SIZE=0x8000 / _HEAP_SIZE=0x10000 シンボルで stack/heap 確保量を決定。
5. TSGetTdb(静的バッファ, -1) で自タスクDBを取得し、abort 処理の下準備
   (コマンドライン再解析ヘルパ呼び出し等)。

### B案 (elf2x68k 標準 crt0) で欠けるもの
- (2) sxkernel 自動起動: elf2x68k crt0 には無い。対策として B案では
  `_sxkernelcomm` シンボル ("sxkernel.x") だけは同じ名前でデータに含めるが、
  自動起動の挙動は再現しない。SX-Window 起動済みの環境からアプリを起動する
  運用では不要なはず、というのが現時点の見立て (未実動)。
- (3) SX バージョン検査: SKELETON 本体の init() が SXVer() で自前検査するので
  アプリ側では代替できている。
- (4) A5 globals / 再入可能性: __MAINR は「再入可能な main ラッパ」で、
  SX のタスクとして再入する前提の作り。elf2x68k crt0 は通常の1回実行前提で
  再入不可。この差は実動確認まで影響不明。
- (5) TSGetTdb の事前取得: 本体の TSSetAbort 近似実装で代替する (上記6)。

## 8. ハンドル引数について
- SKELETON が使う 22 API に SX ハンドル (Handle = void**) を直接取るものはない
  (Window* 等は全てポインタ)。メモリ系 MM API は SXLIB.H のプロトタイプ上も
  同じスタック規約と推定されるが、本調査では **未実測**。

## 9. B案実装の到達点 (2026-11-27 追記)
- b/sxglue.s で上表の全 API (+TSCommunicate, TSSendMes) を実装し、SKELETON 全体が
  elf2x68k でリンク完了 (b/skeleton.x, 14,484B)。ラッパのバイト列は原本と一致
  (TSEventAvail の TSAbort 後の addq #4 のみ追加)。
- 未実装の SX API: SKELETON が使う範囲では **なし**。それ以外の SXLIB API
  (MM 系ハンドル操作、TM/CM/DM の他関数など) は未実装で、必要になったら
  本ノートの規約で機械的に追加できる見込み (未実測の API は番号と詰め直し表を
  SXLIB.L 側の対応ラッパ逆アセンブルで都度確認するのが確実)。

## 10. SXLIB.L コンテナ形式とラッパ大量実測 (2026-11-27 追記、サンプル網羅トラック)
- SXLIB.L は HLK ライブラリ形式: ヘッダ直後にモジュール索引 (685 件、各48B:
  名前16B + オフセット/サイズ BE32 が +28/+32)。モジュール形式は
  `d0 00 <全長:4> <名前 cstr>` の後に記録列が続く:
  - `c0 <節番号> <サイズ:4> <節名 cstr>` = 節定義 (1=text, 2=data, 3=bss, 4=stack)
  - `b2 <節番号> <値:4> <名前 cstr>` = シンボル (節番号 $ff は外部参照)
  - `20 <節> <アドレス:4>` = データ記録開始、`10 <n>` + (n+1) バイト = データ塊
  - `46 ff 00 01` = 外部オペランドの番兵記録 (命令列中では4バイトの仮アドレスとして現れる)
  記録の前後に単独バイトの記録が混ざることがある。テキスト節はこの規則で完全に
  再構成できる (samples/sxlib.py で実装し、既知ラッパで照合済み)。
- この方式で SXCALL.MAC の全 718 コールを調査: SXLIB にラッパがある 655 件のうち
  **628 件を機械生成し、全件アセンブル後に原本とバイト完全一致**を確認
  (b/libsxglue.a、生成器 samples/gen_archive.py)。内訳: クリーン抽出 625 件、
  TSCommunicateS ($A3FF、アボート尾部付き)、errno 尾部付き 2 件 (下記)。
  既存 sxglue.s の 23 件と合わせ **651 API** が elf2x68k から呼べる。
- errno 尾部: MMChHdlNew ($A021) と MMHdlSizeSet ($A03A) のラッパは、エラー時に
  MMMemErrorGet ($A018) を呼び、返値を libc の errno へ格納してから元の結果を返す。
  当初 sxglue2 側では同形に手書きで再現し「オペランド部以外バイト一致」にとどまって
  いた (GAS の `movel %d0,errno` はオペランド部が 0 + 再配置になり、原本の番兵
  46 ff 00 01 と異なる)。2026-11-27 に生成器 gen_glue.py を修正し、errno 格納を
  オペコードワード 0x23c0 + 原本の番兵 0x46ff0001 をそのまま置き、`.reloc` で
  R_68K_32 / errno の再配置を明示する形にした。これにより sxglue2.s の全 199 件
  (クリーン抽出 197 件 + errno 尾部 2 件) がオペランド部を含めバイト完全一致
  (verify.py のリテラル比較で確認)。リンク後は番兵が errno の実アドレスに
  書き換わり、HLK が原本ライブラリをリンクした結果と同一になる。同じ HANDWRITTEN
  ブロックは gen_archive.py も共有するため、アーカイブ経路も再生成時に同形になる。

  同じ尾部を持つ MM/RM 系 23 件 (MMHdlNew、RMResOpen 等) はサンプル未使用のため未対応。
- TSCommunicateS の `cmp.w #-8194,%d0` は原本が CMPI ではなく「即値 EA の CMP」
  (b07c) で符号化されている。GAS は CMPI (0c40) を選ぶため、生成器では原本の
  ワード列をそのまま埋め込んでバイト一致させた (意味は同一)。
- GMAndRects ($A150) のように dbf ループで可変長引数 (Rect 配列) を詰めるラッパもある。
  SXCallCtrlM ($A3A3) は SXCallWindM と同型で、第6引数は SX へ渡さず A0 の受け口
  (WMFind/TSTakeParam と同じ作法)。
- ラッパが存在しない 40 コール (MMNewHandle 等) は別名・内部用で、サンプルからの
  使用はない。抽出不能 4 件 (MNSelect2、RMRscAdd/Get/Remove) もサンプル未使用。

## §11 サンプル移植で確定した実務規約 (2026-11-27)

- **TSFiles の出力バッファは偶数 (できれば 4 バイト) アライメント必須**:
  TSFiles ($A35E 系、FILBUF 形式を返すコール) はバッファ内にロング
  フィールド (dirsec、filelen) を書き込む。`char buf[TS_NAMEMAX]` のような
  素の char 配列を渡すと、コンパイラのスタック配置次第で奇数アドレスに
  なり、カーネル内でバス/アドレスエラーになる (小遣い帳サンプルで実測、
  PC は低位メモリ側 = カーネル内)。XC 純正では偶然問題が出なかった
  潜在不具合。宣言に aligned(4) を付けるのが確実。FILBUF* 型で宣言すれば
  型のアライメントで守られる (文字印字サンプルは無事だった)。
- **tedit の B_MEMSTR コピー問題 (解決、2026-11-27 夜)**: 根本原因は
  私たちの compat 層 (samples/compat/iocslib.h) が B_MEMSTR を素の
  memcpy に置き換えていたこと。本来の B_MEMSTR は IOCS $85
  (TRAP #15 でスーパーバイザモード実行) で、コピー元はカーネルの
  静的デフォルトキーテーブル ((*tEditHdl)->ctrlCode = $062D4A)。
  このアドレスは Human68k が起動時にエリアセットレジスタ
  ($E86001) で設定するスーパーバイザ専用域 (このイメージでは
  $BE000 未満 = DOS 管理開始アドレスまで) の内側にあるため、
  ユーザモードで動く SX タスクが直接読むとハードウェアの
  バスエラー (ベクタ2、FC=ユーザデータ) になり、カーネルが
  システムエラー1 を出す。実測根拠: pix68k を計装して
  group 0 例外を記録 — 落下は読み取り命令そのもの (movew/memcpy の
  Duff ループ内 movel) で addr=$062D48、SR=$0000。境界の両側
  ($0BD000=落下 / $0C0000=正常) でも確認。Mac ix68k で再現しない
  のは、ix68k のメモリ保護 (super_protect_enabled) が既定 OFF の
  ためで、pix68k の実装 (エリアセットでユーザアクセスを遮断)
  が実機準拠。公式 __MAINR.O も SR 操作をしておらず、タスクが
  ユーザモードで動くこと自体は公式環境と同じ。対処: compat の
  B_MEMSTR を libx68k の本物の _iocs_b_memstr に戻し、tedit の
  コピーを再有効化。CNF 配置+コピー有効で正常起動し、計装版
  pix68k でもアプリからのバスエラーゼロを確認。A5 ワークエリア
  説は無関係だった。なお当初「レイアウト依存」と見えたのは、
  CNF の有無でコピー到達自体が変わることと、落下 PC の
  16 進表示の誤読が重なったため。
- **CP932 ファイル名のディスクイメージへの配置**: mtools (mcopy) は
  日本語ファイル名を化けさせる。8.3 形式に収まる名前なら FAT12 の
  ルートディレクトリへ生バイトで直接書くのが確実
  (b/samples/fatadd.py)。小遣い帳.DAT の名前バイトは
  8F AC 8C AD 82 A2 92 A0 + "DAT"。
