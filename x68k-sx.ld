/* Default linker script, for normal executables */
OUTPUT_FORMAT("elf32-m68k", "elf32-m68k", "elf32-m68k")
OUTPUT_ARCH(m68k)
ENTRY(_start)
SECTIONS
{
  .text : {
    _stext = .;
    KEEP (*(.header))
    KEEP (*(SORT(.header.*)))
    _tsr_header_end = .;
    KEEP (*(.tsr.text .tsr.rodata))
    KEEP (*(.tsr.data))
    KEEP (*(.tsr.bss))
    _tsr_end = .;

    . = ALIGN(0x4);
    *(.text .text.*)

    . = ALIGN(0x4);
    /* These are for running static constructors and destructors under ELF.  */
    KEEP (*crtbegin.o(.ctors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    KEEP (*crtbegin.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))

    *(.rodata .rodata.*)

    . = ALIGN(0x4);
    *(.gcc_except_table .gcc_except_table.*)

    . = ALIGN(0x4);
    *(.eh_frame)

    . = ALIGN(0x4);
    __INIT_SECTION__ = . ;
    LONG (0x4e560000)   /* linkw %fp,#0 */
    *(.init)
    SHORT (0x4e5e)      /* unlk %fp */
    SHORT (0x4e75)      /* rts */

    __FINI_SECTION__ = . ;
    LONG (0x4e560000)   /* linkw %fp,#0 */
    *(.fini)
    SHORT (0x4e5e)      /* unlk %fp */
    SHORT (0x4e75)      /* rts */

     _etext = .;
     *(.lit)
  }

  .data : {
    /* B2 stage1: _sxkernelcomm must be the very first bytes of .data,
       matching the A-plan layout (SX may recognize an SX app by the
       "sxkernel.x" string at data+0). */
    *(.data.sxkernel)
    *(.got.plt) *(.got)
    *(.shdata)
    *(.data .data.*)
    _edata = .;
  }

  .bss : {
    . = ALIGN(0x4);
    __bss_start = . ;
    *(.shbss)
    *(.bss .bss.*)
    *(COMMON)
    *(.stack .stack.*)
    /* __end must be the EXACT end of the loaded image.  Do NOT write
       "_end = ALIGN(0x8)" here: a symbol assignment does not advance
       the location counter, so the .bss section (and the bss size in
       the .X header) keeps the unaligned end while __end points up to
       4 bytes past the image.  sxstart.s clears BSS over
       [_edata, __end); with the overshoot, that clear writes past the
       task image into adjacent kernel memory and startup dies
       (the former "(text+data+bss) % 8 == 4" deaths -- the overshoot
       occurs exactly when the natural image end is % 8 == 4, which
       was the only nonzero residue reachable with 4-aligned
       sections).  See SXSTART-NOTES.md section 7.2 (revised). */
    _end = .;
    __end = _end;
    PROVIDE(end = .);
  }

  .comment 0 (NOLOAD) : { [ .comment ] [ .ident ] }
  .stab 0 (NOLOAD) : { [ .stab ] }
  .stabstr 0 (NOLOAD) : { [ .stabstr ] }
}
