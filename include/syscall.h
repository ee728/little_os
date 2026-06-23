#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define container_of(ptr, type, member) ((type *)((char *)(ptr) - offsetof(type, member)))

void terminal_write(const char *str, int len);
int printf(const char *fmt, ...);
size_t strlen(const char *s);

#endif // SYSCALL_H
