CROSS = m68k-xelf-
CC = $(CROSS)gcc
CFLAGS = -Wall -O2 -g -finput-charset=cp932 -fexec-charset=cp932 -D_VARLEN=0 -Iinclude -Wno-unused
LDFLAGS = -nostartfiles -Wl,-T,x68k-sx.ld
TARGET = skeleton-b.x
OBJS = sxstart.o sxinit.o skeleton.o sxglue.o sxabort.o
all: $(TARGET)
# B3: the SX kernel dies during task adoption when the total image
# size (text+data+bss in the .X header) is % 8 == 4.  Link, let
# fixsize.py compute the .bss pad that brings the total to % 8 == 0,
# and relink with it if needed (deterministic -> reproducible).
$(TARGET): $(OBJS) fixsize.py
	$(CC) $(LDFLAGS) -o $@ $(OBJS)
	@pad=$$(python3 fixsize.py $@); \
	if [ "$$pad" != "0" ]; then \
		printf '\t.bss\n\t.align\t4\n__sx_sizepad:\n\t.space\t%s\n' "$$pad" > sxpad.s; \
		$(CC) $(CFLAGS) -c -o sxpad.o sxpad.s; \
		$(CC) $(LDFLAGS) -o $@ $(OBJS) sxpad.o; \
		python3 fixsize.py $@; \
	fi
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
%.o: %.s
	$(CC) $(CFLAGS) -c -o $@ $<
clean:
	-rm -f $(OBJS) $(TARGET) *.elf sxpad.o sxpad.s
.PHONY: all clean
