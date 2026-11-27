/* Debugger probe (testskel hook): display this function's own
 * absolute address in the window title, so the task image load base
 * can be derived: base = title_addr - elf_offset(test_init).
 * The parent then sets an MCP breakpoint at base + elf_offset(main)
 * on a second, identical boot. */
#include <stdio.h>

extern void set_title(const char *);

void test_init(void)
{
	char buf[64];
	sprintf(buf, "TI %lx", (unsigned long)(void *)&test_init);
	set_title(buf);
}
