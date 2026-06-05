#include <stdlib.h>

extern char __heap_start, __heap_end;
static char *brk = &__heap_start;

void terminal_write(const char *str, int len);
void printf(const char *fmt, ...);

char *_sbrk(int size)
{
	if (brk + size > (char *)&__heap_end) {
		printf("_sbrk: heap grows too large\n\r");
		*(int *)(0) = 1;
	}
	char *old_brk = brk;
	brk += size;
	return old_brk;
}

int _close(int file) { return -1; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _read(int file, char *ptr, int len) { return 0; }
int _write(int file, char *ptr, int len)
{
	terminal_write((const char *)ptr, len);
	return len;
}
