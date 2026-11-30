CROSS = m68k-xelf-
CC = $(CROSS)gcc
CFLAGS = -Wall -O2 -g -finput-charset=cp932 -fexec-charset=cp932 -D_VARLEN=0 -Iinclude -Wno-unused
LDFLAGS = -nostartfiles -Wl,-T,x68k-sx.ld
TARGET = skeleton.x
OBJS = sxstart.o sxinit.o skeleton.o sxglue.o sxabort.o
all: $(TARGET)
# History: B3 measured "(text+data+bss) % 8 == 4 dies at adoption"
# and this Makefile used fixsize.py to pad .bss to % 8 == 0.  The
# rule was an artifact (2026-11-28): x68k-sx.ld's symbol-assignment
# "_end = ALIGN(0x8)" left __end 4 bytes past the image end in
# exactly the % 8 == 4 case, and sxstart's BSS clear overran into
# kernel memory.  The linker script now sets __end to the exact
# image end, so no size adjustment is needed (or wanted).
# fixsize.py remains in the tree as a header-inspection utility.
$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
%.o: %.s
	$(CC) $(CFLAGS) -c -o $@ $<
clean:
	-rm -f $(OBJS) $(TARGET) *.elf sxpad.o sxpad.s
.PHONY: all clean
