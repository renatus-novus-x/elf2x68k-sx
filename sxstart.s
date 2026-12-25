| sxstart.s -- SX-Window startup for elf2x68k (B3, v3).
| Replaces libx68k crt0 AND __crt1_startup for SX task programs.
| B2 lineage verified 2026-11-27: skeleton.x shows the standard
| window on SX (VM pix68k + startup registration), byte-identical
| screenshot to the native-GCC (plan A) build.
|
| ADOPTION MODEL (measured in B3, see SXSTART-NOTES.md / B-LOG.md):
| $A41E does not "return" in the console process.  The SX kernel
| creates the task from a FRESH copy of the program image and
| starts it at Xcmdhead + the header's start-address offset
| (+8 field).  In this startup that offset is the linker-computed
| __sx_task_entry - Xcmdhead, i.e. the instruction after the
| $A41E word.  (The B2 lineage copied __MAINR's layout constant
| 0xa2 there; it survived only because 0xa2 happened to land
| mid-dance, and removing one 6-byte instruction shifted a zero
| word onto it -- the old "A1 reload is required" rule.  Solved
| 2026-12-25, SXSTART-NOTES.md section 7.7.)  Consequences:
|   - .data/.bss writes made before $A41E are NOT visible after it
|     (the save_a0..a3 slots read back as 0 in the task instance;
|     B2's crt fill was therefore effectively filling zeros).
|   - Entry registers after $A41E are set by the kernel:
|     A2 = task command-line area (zeroed when launched without
|     arguments), A3 = task environment area (long size + strings).
|     A0/A1 do NOT point at a DOS MCB / SXLIB globals for this
|     layout (A1+20 dereference bus-errors), so they are not used.
|   - Adoption does NOT depend on the total image size.  The B3-era
|     rule "(text+data+bss) % 8 == 4 dies at adoption" was an
|     artifact of this environment: x68k-sx.ld set __end with a
|     symbol assignment "_end = ALIGN(0x8)", which does not extend
|     the .bss section, so __end pointed 4 bytes past the loaded
|     image exactly when the image end was % 8 == 4, and the BSS
|     clear below wrote past the image into kernel memory.  The
|     linker script now sets __end to the exact image end, and
|     % 8 == 4 images run fine (verified 2026-11-28; see
|     SXSTART-NOTES.md section 7.2, revised).  Genuine __MAINR
|     builds (native XC / elf2x68k XC library) were never affected.
|
| Flow:
|   [Xcmdhead 32B]["OBJR" header at entry-0x20.  EMPIRICAL: ShEV
|    launches a startup-registered file as an SX task only if it
|    carries this header (B2 probe5 vs probe4).]
|   _start: "#NEWLIB" prologue marker (as crt0), then a replica of
|   __MAINR's __main flow (decoded from the plan-A binary):
|     1. save entry regs (A0=MCB, A1=BSS end, A2=cmdline, A3=env).
|     2. SP := BSS end + 64, exactly as __main.  REQUIRED: with SP
|        pointing into .data, the $A41E adoption crashes the
|        kernel (B2 probe19 vs probe21).
|     3. SETBLOCK shrink (as __main), copy the 0x15a-byte template
|        starting at _sxkernelcomm to buf, DOS _EXEC _PATHCHK
|        (mode 2, result ignored), then _LOADEXEC (mode 0) of
|        "sxkernel.x".  (B2's DOS _PRINT before the dance is GONE:
|        B3 retested with the size effect removed -- it is not
|        required, the earlier observation was a size artifact.)
|     4. LOADEXEC >= 0 -> DOS _EXIT (a kernel session was started
|        and has ended).  LOADEXEC < 0 -> bare SXVer call; version
|        < 0x10A -> error print + exit; else $A41E adopts this
|        process as an SX task.
|     5. (task instance) Capture task-context A2/A3.  Allocate the
|        heap and stack with the SX memory manager, mirroring
|        __main: MMChHdlNew ($A021) + MMHdlLock ($A040), sizes
|        from the libx68k _heap_size / _stack_size symbols (the
|        same knobs crt0 uses; an app may override them at link
|        time).  Fall back to the static .bss arena/stack if an
|        MM allocation fails.
|     6. Clear BSS over [_edata, __end) using LINKER symbols only
|        (the crt0 method via *(MCB+0x30) kills the kernel here,
|        B2 R3 vs R4).  THEN fill the libx68k crt variables
|        (B2 filled them before the clear, so they ended up 0;
|        order fixed in v3).  _MCB/_PSP are 0: an SX task block
|        has no DOS MCB (measured).
|     7. Switch SP to the MM stack (or static stack), call
|        __sx_init0() in sxinit.c: TSGetTdb prefetch, environ and
|        argc/argv construction, __INIT_SECTION__, atexit, then
|        main(argc, argv, environ) and exit(ret) so stdio is
|        flushed.  __crt1_startup itself must NOT be used: it
|        bus-errors in SX task context (B2 R6/W1).
| Differences vs __MAINR that remain (documented, deliberate):
|   - no A5 task-globals block: for this layout A1 does not point
|     at usable globals (measured, B3); sxglue needs none.
|   - MM heap/stack handles are not disposed at exit (the kernel
|     reclaims a task's MM blocks at teardown; disposing the stack
|     handle from an atexit handler running on that stack would
|     be unsafe).  __main disposed its heap handle explicitly.
	.text
	.globl	Xcmdhead
Xcmdhead:
	.ascii	"OBJR"
	.long	0
	.long	__sx_task_entry - Xcmdhead	| start address offset:
	| offset from Xcmdhead to the task-side entry (the code after
	| $A41E and its error block).  The genuine value 0xa2 is __MAINR's
	| own layout constant (Xcmdhead at entry-0x20, task code at
	| entry+0x82); copying it verbatim made SX start our task in the
	| middle of the DOS dance (at the LOADEXEC argument pushes).
	.long	0x478				| work size
	.space	16, 0

	.globl	_start
_start:
	bra.s	_start_1
	.string	"#NEWLIB"
	.even
	.globl	__cxx_x68k_odd_relocation
__cxx_x68k_odd_relocation:
	.long	0

_start_1:
	| ---- save entry registers (storage is .data: BSS not clear yet)
	move.l	%a0, save_a0
	move.l	%a1, save_a1
	move.l	%a2, save_a2
	move.l	%a3, save_a3
	| ---- SP := BSS end + 64, exactly as __main (REQUIRED, header 2)
	lea	64(%a1), %a1
	movea.l	%a1, %sp
	| ---- SETBLOCK shrink, as __main: memptr=MCB+16,
	|      len = (BSS end + 64) - memptr.
	move.l	save_a0, %a0
	lea	16(%a0), %a0
	move.l	save_a1, %a1
	lea	64(%a1), %a1
	suba.l	%a0, %a1
	move.l	%a1, %sp@-
	pea	%a0@
	.short	0xff4a			| DOS _SETBLOCK
	| ---- copy template: 0x15a bytes from _sxkernelcomm to buf
	lea	_sxkernelcomm, %a0
	lea	buf, %a1
	move.w	#0x159, %d0
3:	move.b	%a0@+, %a1@+
	dbf	%d0, 3b
	clr.b	%a1@
	| ---- PATHCHK (mode 2), result ignored (as __main)
	clr.l	%sp@-
	pea	buf+0x5a
	pea	buf
	move.w	#2, %sp@-
	.short	0xff4b			| DOS _EXEC/_PATHCHK
	| ---- LOADEXEC (mode 0)
	clr.l	%sp@-
	pea	buf+0x5a
	pea	buf
	clr.w	%sp@-
	.short	0xff4b			| DOS _EXEC/_LOADEXEC
	tst.l	%d0
	bpl	8f			| >= 0: session ended -> exit
	.word	0xa3e9			| SXVer (bare call, as __main)
	cmp.w	#266, %d0
	bcs	9f			| < 0x10A: error exit
	pea	buf+0x5a
	pea	buf
	pea	buf
	.word	0xa41e			| TSInitTsk family: adopt as task
	| ==== console instance, adoption refused ====
	| $A41E returns here in the DOS (console) context when no SX
	| session is running (measured return value D0=$78, FSX resident
	| but session-less): print the error and exit, exactly like
	| __MAINR's __main, whose fall-through after $A41E is this same
	| error block.  A task never falls through into this block: SX
	| starts tasks at __sx_task_entry (the Xcmdhead start offset
	| above), past the block -- again as in __main's layout.
	pea	buf
	.short	0xff09			| DOS _PRINT
	addq.l	#4, %sp
	pea	err_suffix
	.short	0xff09			| DOS _PRINT
	addq.l	#4, %sp
	.short	0xff00			| DOS _EXIT
	| ==== task instance (fresh image; kernel-set registers) ====
	.globl	__sx_task_entry
__sx_task_entry:
	| ---- capture task-context command line / environment
	move.l	%a2, __sx_task_cmdline
	move.l	%a3, __sx_task_env
	| ---- heap via SX MM (mirror __main): size = _heap_size,
	|      minimum 8192, +13, bit0 cleared.
	move.l	_heap_size, %d0
	cmp.l	#8192, %d0
	bcc.s	1f
	move.l	#8192, %d0
1:	add.l	#13, %d0
	and.l	#-2, %d0
	move.l	%d0, __sx_heap_req
	move.l	%d0, %sp@-
	.word	0xa021			| MMChHdlNew
	addq.l	#4, %sp
	move.l	%d0, __sx_heap_hdl
	tst.l	%d0
	beq.s	2f			| no handle -> static fallback
	move.l	%d0, %sp@-
	.word	0xa040			| MMHdlLock
	addq.l	#4, %sp
	move.l	__sx_heap_hdl, %a0
	move.l	%a0@, %d0		| heap base = *handle
	beq.s	2f
	move.l	%d0, __sx_heap_base
2:
	| ---- stack via SX MM (mirror __main): size = _stack_size,
	|      minimum 4096, bit0 cleared, +1024.
	move.l	_stack_size, %d0
	cmp.l	#4096, %d0
	bcc.s	1f
	move.l	#4096, %d0
1:	and.l	#-2, %d0
	add.l	#1024, %d0
	move.l	%d0, __sx_stack_req
	move.l	%d0, %sp@-
	.word	0xa021			| MMChHdlNew
	addq.l	#4, %sp
	move.l	%d0, __sx_stack_hdl
	tst.l	%d0
	beq.s	2f
	move.l	%d0, %sp@-
	.word	0xa040			| MMHdlLock
	addq.l	#4, %sp
	move.l	__sx_stack_hdl, %a0
	move.l	%a0@, %d0
	beq.s	2f
	add.l	__sx_stack_req, %d0	| SP = base + size + 1024
	move.l	%d0, __sx_new_sp
2:
	| ---- clear BSS over [_edata, __end) (linker symbols only)
	lea	_edata, %a0
	lea	__end, %a1
	bra.s	2f
1:	clr.l	%a0@+
2:	cmpa.l	%a1, %a0
	blo.s	1b
	| ---- fill crt0 variables (after the clear; _crt0vars layout)
	move.l	#0, _MCB		| no DOS MCB in task context
	move.l	#0, _PSP
	lea	Xcmdhead, %a0
	move.l	%a0, _PSTA		| text start
	lea	__end, %a0
	move.l	%a0, _PEND
	move.l	%a0, _BEND
	lea	__bss_start, %a0
	move.l	%a0, _BSTA
	move.l	__sx_task_env, _ENV0
	move.l	__sx_task_cmdline, _cmdline
	lea	__sx_stack_bottom, %a0
	move.l	%a0, _SSTA		| nominal (static fallback range)
	lea	__sx_stack_top, %a0
	move.l	%a0, _SEND
	| ---- heap range for sbrk: MM heap if allocated, else arena
	move.l	__sx_heap_base, %d0
	bne.s	1f
	lea	__arena_start, %a0
	move.l	%a0, _HSTA
	lea	__arena_end, %a0
	move.l	%a0, _HEND
	move.l	%a0, _HMAX
	bra.s	2f
1:	move.l	%d0, _HSTA
	add.l	__sx_heap_req, %d0
	move.l	%d0, _HEND
	move.l	%d0, _HMAX
2:
	| ---- switch stack and enter the C runtime init
	move.l	__sx_new_sp, %d0
	bne.s	1f
	move.l	#__sx_stack_top, %d0
1:	movea.l	%d0, %sp
	suba.l	%a6, %a6
	jsr	__sx_init0		| sxinit.c: main + exit, no return
	move.w	#0, %sp@-		| safety net
	.short	0xff00			| DOS _EXIT
8:
	.short	0xff00			| DOS _EXIT
9:
	| error path, as __main: print name + " not found" suffix
	pea	buf
	.short	0xff09			| DOS _PRINT
	addq.l	#4, %sp
	pea	err_suffix
	.short	0xff09			| DOS _PRINT
	addq.l	#4, %sp
	.short	0xff00			| DOS _EXIT

	.data
	.align	4
save_a0:	.space	4
save_a1:	.space	4
save_a2:	.space	4
save_a3:	.space	4
	.globl	__sx_task_cmdline
__sx_task_cmdline:	.space	4
	.globl	__sx_task_env
__sx_task_env:		.space	4
	.globl	__sx_heap_hdl
__sx_heap_hdl:		.space	4
	.globl	__sx_heap_base
__sx_heap_base:		.space	4
__sx_heap_req:		.space	4
	.globl	__sx_stack_hdl
__sx_stack_hdl:		.space	4
__sx_stack_req:		.space	4
	.globl	__sx_new_sp
__sx_new_sp:		.space	4
err_suffix:
	.byte	0x20, 0x82, 0xaa, 0x8c, 0xa9, 0x82, 0xc2, 0x82
	.byte	0xa9, 0x82, 0xe8, 0x82, 0xdc, 0x82, 0xb9, 0x82
	.byte	0xf1, 0x0d, 0x0a, 0x24, 0x00
	.align	4
buf:		.space	0x15b
	.bss
	.align	4
__sx_stack_bottom:
	.space	0x8000
__sx_stack_top:
__arena_start:
	.space	0x10000
__arena_end:
	.end
