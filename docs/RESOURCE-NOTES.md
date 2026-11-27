# RESOURCE-NOTES — SX-WINDOW .LB リソースファイルの形式と作成手順

2026-11-27 確定。実測の根拠: キット付属 .LB 全 11 ファイルのバイト解析
+ リソースマネージャ自身をオラクルにした列挙アプリ `b/resdump.c`
(TSResOpen + TSRscGet で全リソースの type/id/size/内容チェックサムを
取得し、パーサ出力と全件一致)。パーサは `b/samples/lbparse.py`。

## 1. .LB コンテナ形式 (全てビッグエンディアン)

```
+0x00  u32  dataOff   リソースマップの開始オフセット (= 0x10 + 8*numTypes)
+0x04  u32  numTypes  リソースタイプ数
+0x08  u32  opaque A  作成セッションの値 (ローダは無視。カーネル書出しでは 0)
+0x0C  u32  opaque B  同上 (カーネル書出しでは 9 だった。意味未解明)
+0x10  タイプ表: numTypes 個の { u32 opaque, char type[4] }
+dataOff  リソースマップ:
           u32 opaque (作成セッションのポインタ)
           タイプ表の順に、タイプごとのブロック:
             u32 blkField (= 16 + 16*count)
             u32 count
             char type[4]
             u32 opaque
             u32 '$$$$' (0x24242424)
             count 個の参照エントリ (各 16 バイト):
               u32 id<<16   (ID は上位 16 ビット。下位は 0)
               u32 size     データ実長
               u32 opaque   (作成セッションのポインタ)
               u32 dataOff  データ本体の絶対ファイルオフセット
           ブロック長 = 20 + 16*count
データ本体: 参照エントリの dataOff が指す位置に実データが置かれる。
          純正ファイルではマップ直後に参照順に連続配置される。
```

opaque フィールド群は、作成時のメモリイメージ (リンクリストのポインタ等)
がそのまま保存されたものと考えられる。カーネル自身が書いたファイル
(§3 の NEWRES.LB) では、そのセッションの実ポインタ (0x00bfe5xx) が
入っていた。ローダは位置関係から再構築するため、これらの値に依存しない。

検証範囲: 194 B (ダイアログ.LB、1タイプ1件) 〜 121,878 B (ivm.lb)、
リソースエディタ .LB (32タイプ) を含む全 11 ファイルで、タイプ/ID/
サイズ/データチェックサムがオラクル (実カーネル) の列挙と完全一致。

## 2. リソースデータの形式 (主要タイプ)

- PAT2/PAT3/PAT4: RectImg そのもの。先頭 8 バイトが bounds Rect
  (left, top, right, bottom の各 s16)、続いてプレーンごとのビットマップ。
  例: 16x16 の PAT3 = 8 + 3プレーン*16行*2バイト = 104 バイト。
  描画は GMFillRImg(RectImg*)、または img->data を GMPenPat に渡し
  GMPenMode(G_PPAT<<8) + GMFillRect。
- DITL: ダイアログ項目リスト。先頭 s16 = 項目数-1、以降は項目ごとに
  { Rect (表示位置), s16 タイプ (RADIO/CHECK/BUTTON/EDIT/PICT/ICON/
  USER の種別+有効フラグ), 可変長データ (LASCII 等) }。
  詳細は書籍1 APPENDIX「リソースの種類と内容」。
- その他のタイプ (MENU/CNTL/MCSR/STR#/ICN# 等) のデータ形式は
  書籍1 APPENDIX と書籍2 第2部リファレンスを参照。

## 3. 新規リソース作成手順 (RLK.X 相当) — 実証済み

純正 RLK.X を使わず、SX アプリ自身にリソースマネージャ経由で
.LB を書かせる方法が b/ 環境で成立した (カーネルが書くので形式は
保証される)。実物: `b/resmake.c` → `b/NEWRES.LB` (PAT3 x2件)。

```c
Handle rh = TSResNew();                       /* 新規リソースファイルをカレントに */
/* データは MM ハンドルで用意する */
_Handle dh = MMChHdlNew(size);
MMHdlLock(dh); /* ... データを書く ... */ MMHdlUnlock(dh);
_Handle r = TSRscAdd(type, id, dh, size);      /* 第4引数 = データサイズ */
int e = TSResSave("A:\\NEWRES.LB");           /* 0 = 成功 */
```

利用側 (通常の手順): `TSResOpen(path)` → `TSResLoad()` →
`TSRscGet(type, id)`。実証: `b/respic.c` が NEWRES.LB の PAT3 を
ペンパターンとしてウィンドウへ描画 (shots-vm/samples/respic-newres-f7200.png)。
列挙検証は `b/resdump.c` (TARGET.LB を開き RESOUT.TXT に全件出力)。

再現コマンド:
- `b/samples/run_resmake.sh` — resmake.x を起動し NEWRES.LB を抽出
- `b/samples/run_resdump.sh <file.lb>` — 任意の .LB をカーネルで列挙
- `b/samples/run_respic.sh` — respic.x で NEWRES.LB を描画確認
- `python3 b/samples/lbparse.py <file.lb>` — ホスト側パース

制約・注意:
- TSResSave のパスは 8.3 形式推奨 (ロングネームでも動くかは未検証)。
- TSRscAdd の第4引数の意味は「データサイズ」で実証 (104 を渡し
  104 バイトで保存された)。属性指定の有無は未解明。
- 純正 RLK.X (リソース定義テキストから .LB をリンクするツール) の
  A案環境での動作確認は未実施。本手順で代替できるため優先度低。

## 4. サンプル付属 .LB の配置方法 (テスト時)

アプリ側のリソース探索は2方式ある (サンプルソースで確認):
1. 自分のタスク名から "<タスク名>.LB" を組み立て TSSearchFile で
   自分のディレクトリを探す (ダイアログ、ファイル操作、目覚まし時計)。
   → テストでは SKELETON.LB として配置 (b/samples/run_test_lb.sh)。
2. 固定の日本語名で探す (イメージ編集.lb、ペイント.lb、爆弾ゲーム.LB)。
   → Human68k ロングネーム FAT 形式で配置する必要がある
   (b/samples/run_test_lb2.sh + fataddl.py)。

Human68k ロングネーム FAT ディレクトリエントリ (実物 SXWORK3I.xdf で実測):
通常の 8.3 エントリのうち、属性バイトの直後 (オフセット 12〜21) に
名前の 9〜18 バイト目がゼロ詰めで続く (最大 18 バイト)。
b/samples/fataddl.py がこの形式で書き込む。

## 5. 関連する実測メモ

- .LB は実行ファイルに内蔵できない (書籍1 3-2-4)。必ず外部ファイル。
- TSResOpen の戻り値は成功時 0xbfe5e0 (カレントリソースのスロット)
  で、ファイルごとに変わらない。成否は TSRscGet の結果で判断する。
- stdio の fopen "a" はファイルが無いと作らない (libx68k)。新規作成は
  "w" を使う。8.3 を超える名前は黙って切り詰められる (RESPICLOG→RESPICLO)。
