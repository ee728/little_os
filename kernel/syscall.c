#include "syscall.h"

extern char __heap_start, __heap_end;
static char *brk = &__heap_start;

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

void terminal_write(const char *str, int len)
{
	for (int i = 0; i < len; i++)
	{
		*(char *)(0x10000000UL) = str[i];
	}
}


int _close(int file) { return -1; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _read(int file, char *ptr, int len) { return 0; }

int _write(int file, char *ptr, int len)
{
	terminal_write((const char *)ptr, len);
	return len;
}

static void put_char(char c)
{
	terminal_write(&c, 1);
}

static void put_string(const char *s)
{
	if (!s)
		s = "(null)";
	int len = 0;
	while (s[len])
		len++;
	terminal_write(s, len);
}

static void put_unsigned(__uint32_t num, int base, int is_upper)
{
	const char *digits = is_upper ? "0123456789ABCDEF" : "0123456789abcdef";
	char buf[12]; // uint32 最大 10 位十进制 / 8 位十六进制
	int i = 0;

	if (num == 0)
	{
		put_char('0');
		return;
	}

	while (num > 0)
	{
		buf[i++] = digits[num % base];
		num /= base;
	}

	// 反向输出
	while (--i >= 0)
	{
		put_char(buf[i]);
	}
}

static void put_signed(__int32_t num)
{
	if (num < 0)
	{
		put_char('-');
		num = -num;
	}
	put_unsigned((__uint32_t)num, 10, 0);
}

int printf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);

	while (*fmt)
	{
		if (*fmt != '%')
		{
			put_char(*fmt++);
			continue;
		}

		fmt++; // 跳过 '%'
		switch (*fmt)
		{
		case 'd':
		case 'i':
			put_signed(va_arg(args, __int32_t));
			break;
		case 'u':
			put_unsigned(va_arg(args, __uint32_t), 10, 0);
			break;
		case 'x':
			put_unsigned(va_arg(args, __uint32_t), 16, 0);
			break;
		case 'X':
			put_unsigned(va_arg(args, __uint32_t), 16, 1);
			break;
		case 's':
			put_string(va_arg(args, const char *));
			break;
		case 'c':
			put_char((char)va_arg(args, int));
			break;
		case '%':
			put_char('%');
			break;
		default:
			// 不支持的格式符，原样输出
			put_char('%');
			put_char(*fmt);
			break;
		}
		fmt++;
	}

	va_end(args);
	return 0;
}


size_t strlen(const char *s)
{
	size_t len = 0;
	while (*s++)
		len++;
	return len;
}
