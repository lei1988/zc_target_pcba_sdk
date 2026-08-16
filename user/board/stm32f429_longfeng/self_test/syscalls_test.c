/**
 * @file    syscalls_test.c
 * @brief   自测可执行文件专用的 newlib 系统调用桩函数
 *
 * 仅用于本机自测 ELF（TARGET_EXEC_FILE），不随交付给客户的静态库分发——
 * 客户工程通常已有自己的 syscalls 实现，我方静态库不应该提供会与客户实现
 * 冲突的同名符号（见 stub_syscalls_lib.c 的说明）。
 *
 * _write 路由到 USART1（zc_uart_send），使 printf 输出可以在自测阶段直接
 * 通过串口观察，其余系统调用只做最小化实现以满足链接，不追求完整语义。
 */
#include <sys/stat.h>
#include <errno.h>
#include "zc_uart_api.h"

#undef errno
extern int errno;

/** @brief 供 zc_delay_us（DWT 计数）之外的堆分配使用，链接脚本提供 _end 符号 */
extern char _end;
static char *s_heap_ptr = &_end;

int _write(int fd, char *ptr, int len)
{
    (void)fd;
    zc_uart_send(1, (const uint8_t *)ptr, (uint16_t)len, 100);
    return len;
}

int _read(int fd, char *ptr, int len)
{
    (void)fd;
    (void)ptr;
    (void)len;
    return 0;
}

int _close(int fd)
{
    (void)fd;
    return -1;
}

int _fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int fd)
{
    (void)fd;
    return 1;
}

int _lseek(int fd, int ptr, int dir)
{
    (void)fd;
    (void)ptr;
    (void)dir;
    return 0;
}

void *_sbrk(int incr)
{
    char *prev = s_heap_ptr;
    s_heap_ptr += incr;
    return prev;
}

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

void _exit(int status)
{
    (void)status;
    while (1) { }
}

/**
 * @brief __libc_init_array 启动时调用的构造函数初始化入口
 *
 * newlib 的 crt 启动代码固定引用此符号；标准裸机工程在没有额外静态构造
 * 需求时提供空实现即可，链接脚本本身不产生 .init 段的实际内容。
 */
void _init(void)
{
}
