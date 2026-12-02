/*
 * t1_5_pty_loopback.c —— 用伪终端（pty）在 PC 上验证串口管道
 *
 * 原理：pty 有一对文件描述符——
 *   主端（master）我们拿在手里，扮演“对端设备”（之后是舵机）；
 *   从端（slave）有设备路径，交给 uart_open()，和真串口一模一样。
 * 子进程把主端收到的字节原样写回，就形成了一个回环。
 *
 * 验证两件事：
 *   1. 字节能完整出去、完整回来（内容逐字节比对）
 *   2. 没数据时 select 能按时超时（返回 0，而不是卡死）
 */
#define _GNU_SOURCE  /* posix_openpt / ptsname 需要 */
#include "../uart_port.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

static int fail(int fd, pid_t child)
{
    uart_close(fd);
    kill(child, SIGKILL);
    waitpid(child, NULL, 0);
    return 1;
}

static void hexdump(const char *tag, const unsigned char *p, size_t n)
{
    printf("%s (%zu 字节):", tag, n);
    for (size_t i = 0; i < n; i++)
        printf(" %02X", p[i]);
    printf("\n");
}

/* 子进程：把主端读到的字节原样写回，扮演舵机。 */
static void echo_loop(int master_fd)
{
    unsigned char buf[256];
    for (;;) {
        ssize_t r = read(master_fd, buf, sizeof(buf));
        if (r <= 0)
            _exit(0);
        size_t off = 0;
        while (off < (size_t)r) {
            ssize_t w = write(master_fd, buf + off, (size_t)r - off);
            if (w <= 0)
                _exit(1);
            off += (size_t)w;
        }
    }
}

int main(void)
{
    int master_fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (master_fd < 0 || grantpt(master_fd) < 0 || unlockpt(master_fd) < 0) {
        perror("posix_openpt/grantpt/unlockpt");
        return 1;
    }
    const char *slave_path = ptsname(master_fd);
    if (!slave_path) {
        perror("ptsname");
        return 1;
    }
    printf("pty 从端路径: %s\n", slave_path);

    pid_t child = fork();
    if (child < 0) {
        perror("fork");
        return 1;
    }
    if (child == 0)
        echo_loop(master_fd); /* 子进程永不返回 */

    int fd = uart_open(slave_path, 115200);
    if (fd < 0) {
        perror("uart_open");
        kill(child, SIGKILL);
        waitpid(child, NULL, 0);
        return 1;
    }

    const char *msg = "HELLO-UART-8N1-0123456789";
    const size_t msg_len = strlen(msg);
    printf("发送: \"%s\"\n", msg);

    if (uart_write_all(fd, msg, msg_len) != (ssize_t)msg_len) {
        perror("uart_write_all");
        return fail(fd, child);
    }

    unsigned char rx[256] = {0};
    ssize_t n = uart_read_timeout(fd, rx, msg_len, 500);
    if (n < 0) {
        perror("uart_read_timeout");
        return fail(fd, child);
    }
    hexdump("收到", rx, (size_t)n);

    int ok = (n == (ssize_t)msg_len) && memcmp(rx, msg, msg_len) == 0;

    /* 第二轮：不该有数据，验证超时路径 */
    ssize_t n2 = uart_read_timeout(fd, rx, sizeof(rx), 200);
    printf("空读返回: %zd （期望 0 = 超时）\n", n2);
    ok = ok && (n2 == 0);

    uart_close(fd);
    kill(child, SIGKILL);
    waitpid(child, NULL, 0);

    printf("\n结果: %s\n", ok ? "PASS —— 字节管道透明、超时正常" :
                              "FAIL —— 检查 raw 模式 / select 超时实现");
    return ok ? 0 : 1;
}
