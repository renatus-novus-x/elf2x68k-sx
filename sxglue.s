| sxglue.s -- SXLIB compatible wrappers for elf2x68k (GNU as, m68k)
| Convention measured from A-plan SKELETON.X disassembly (see ../SXCALL-NOTES.md):
|  - repush C args right-to-left, packed: int/BOOLEAN = 2 bytes, long/ptr/LPoint = 4 bytes
|  - emit exactly one A-line word, SX system reads args from stack
|  - return value in %d0 (pointer results in %a0 -> %d0, except WMFind/TSTakeParam
|    where %a0 is stored through an out-arg that is NOT passed to SX)
|  - wrapper cleans the packed bytes
	.text

| ---- zero-arg, return in %d0 ----
	.globl	SXVer
SXVer:	.word	0xa3e9
	rts
	.globl	EMLStill
EMLStill: .word	0xa0aa
	rts
	.globl	TSGetID
TSGetID: .word	0xa360
	rts
	.globl	TSGetWindowPos
TSGetWindowPos: .word 0xa35e
	rts

| ---- one pointer arg ----
	.globl	GMSetGraph
GMSetGraph:
	move.l	4(%sp),-(%sp)
	.word	0xa131
	addq.l	#4,%sp
	rts
	.globl	WMShow
WMShow:	move.l	4(%sp),-(%sp)
	.word	0xa207
	addq.l	#4,%sp
	rts
	.globl	WMSelect
WMSelect:
	move.l	4(%sp),-(%sp)
	.word	0xa1fe
	addq.l	#4,%sp
	rts
	.globl	WMUpdate
WMUpdate:
	move.l	4(%sp),-(%sp)
	.word	0xa20d
	addq.l	#4,%sp
	rts
	.globl	WMUpdtOver
WMUpdtOver:
	move.l	4(%sp),-(%sp)
	.word	0xa20e
	addq.l	#4,%sp
	rts
	.globl	WMDispose
WMDispose:
	move.l	4(%sp),-(%sp)
	.word	0xa1fc
	addq.l	#4,%sp
	rts

| ---- one int arg (packed to word) ----
	.globl	GMForeColor
GMForeColor:
	move.w	6(%sp),-(%sp)
	.word	0xa147
	addq.l	#2,%sp
	rts
	.globl	GMBackColor
GMBackColor:
	move.w	6(%sp),-(%sp)
	.word	0xa148
	addq.l	#2,%sp
	rts

| ---- (int, ptr) with $DFFE abort check ----
	.globl	TSEventAvail
TSEventAvail:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.w	-(%a0),-(%sp)
	.word	0xa357
	addq.l	#6,%sp
	cmp.w	#-8194,%d0
	bne.s	1f
	move.l	%d0,-(%sp)
	jsr	TSAbort
	addq.l	#4,%sp	| only reached if TSAbort ever returns (original: noreturn)
1:	rts
	.globl	TSSendMes
TSSendMes:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.w	-(%a0),-(%sp)
	.word	0xa418
	addq.l	#6,%sp
	cmp.w	#-8194,%d0
	bne.s	1f
	move.l	%d0,-(%sp)
	jsr	TSAbort
	addq.l	#4,%sp
1:	rts

| ---- (int, ptr) without abort check ----
	.globl	DMError
DMError:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.w	-(%a0),-(%sp)
	.word	0xa2f6
	addq.l	#6,%sp
	rts
	.globl	TSErrDialogN
TSErrDialogN:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.w	-(%a0),-(%sp)
	.word	0xa443
	addq.l	#6,%sp
	rts

| ---- TSGetTdb(Task*, int): int packed first (deeper), ptr on top ----
	.globl	TSGetTdb
TSGetTdb:
	lea	12(%sp),%a0
	move.w	-(%a0),-(%sp)
	subq.l	#2,%a0
	move.l	-(%a0),-(%sp)
	.word	0xa35b
	addq.l	#6,%sp
	rts

| ---- TSCommunicate(int, ptr, int) with abort check ----
	.globl	TSCommunicate
TSCommunicate:
	lea	16(%sp),%a0
	move.w	-(%a0),-(%sp)
	subq.l	#2,%a0
	move.l	-(%a0),-(%sp)
	move.w	-(%a0),-(%sp)
	.word	0xa35f
	addq.l	#8,%sp
	cmp.w	#-8194,%d0
	bne.s	1f
	move.l	%d0,-(%sp)
	jsr	TSAbort
	addq.l	#4,%sp
1:	rts

| ---- (ptr, ptr-or-LPoint) 8-byte packed ----
	.globl	GMSlideRect
GMSlideRect:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.l	-(%a0),-(%sp)
	.word	0xa152
	addq.l	#8,%sp
	rts
	.globl	SXCallWindM
SXCallWindM:
	lea	12(%sp),%a0
	move.l	-(%a0),-(%sp)
	move.l	-(%a0),-(%sp)
	.word	0xa3a2
	addq.l	#8,%sp
	rts

| ---- WMOpen: 8 args, link frame, return %a0 -> %d0 ----
	.globl	WMOpen
WMOpen:	link	%fp,#0
	move.l	36(%fp),-(%sp)	| arg8 long
	move.w	34(%fp),-(%sp)	| arg7 BOOLEAN
	move.l	28(%fp),-(%sp)	| arg6 ptr
	move.w	26(%fp),-(%sp)	| arg5 int
	move.w	22(%fp),-(%sp)	| arg4 BOOLEAN
	move.l	16(%fp),-(%sp)	| arg3 _LASCII (ptr)
	move.l	12(%fp),-(%sp)	| arg2 Rect*
	move.l	8(%fp),-(%sp)	| arg1 Window*
	.word	0xa1f9
	move.l	%a0,%d0
	unlk	%fp
	rts

| ---- WMFind(LPoint, Window**): only arg1 to SX, %a0 stored to *arg2 ----
	.globl	WMFind
WMFind:	link	%fp,#0
	move.l	8(%fp),-(%sp)
	.word	0xa1fd
	movea.l	12(%fp),%a1
	move.l	%a0,(%a1)
	unlk	%fp
	rts

| ---- TSTakeParam: args1-5 packed (ptr,ptr,ptr,int,ptr), arg6 = %a0 out ----
	.globl	TSTakeParam
TSTakeParam:
	lea	24(%sp),%a0	| %a0 -> arg6 slot
	move.l	-(%a0),-(%sp)	| arg5 char**
	move.w	-(%a0),-(%sp)	| arg4 int (low word)
	subq.l	#2,%a0
	move.l	-(%a0),-(%sp)	| arg3 char*
	move.l	-(%a0),-(%sp)	| arg2 Rect*
	move.l	-(%a0),-(%sp)	| arg1 _LASCII (ptr)
	.word	0xa3ea
	lea	18(%sp),%sp
	tst.l	24(%sp)		| arg6 char**
	beq.s	1f
	movea.l	24(%sp),%a1
	move.l	%a0,(%a1)
1:	rts
