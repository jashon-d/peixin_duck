#define _DEFAULT_SOURCE
#include "uart_port.h"

#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

/* 把整数波特率翻译成 termios 的 speed_t。不在表里就返回 0（非法）。 */
static speed_t baud_to_speed(int baud)
{
    switch (baud) {
    case 9600:     return B9600;
    case 57600:    return B57600;
    case 115200:   return B115200;
    case 500000:   return B500000;
    case 1000000:  return B1000000;
    case 2000000:  return B2000000;
    case 3000000:  return B3000000;
    default:       return 0;
    }
}

/* ==================== 需要你实现（1/2） ====================
 * 目标：把 fd 配成“透明管道”：raw 模式 + 8N1 + 无流控。
 *
 * 提示（按顺序做）：
 *   1. struct termios tio; tcgetattr(fd, &tio) 先读出当前配置
 *   2. cfmakeraw(&tio)  —— 一次关掉 ICANON/ECHO/ISIG/ICRNL/OPOST/IXON...
 *   3. 数据位：tio.c_cflag |= CS8;  并清掉 PARENB（无校验）、CSTOPB（1 停止位）
 *   4. 本地连接与接收使能：tio.c_cflag |= CLOCAL | CREAD
 *   5. 硬件流控：tio.c_cflag &= ~CRTSCTS
 *   6. 波特率：cfsetispeed(&tio, sp); cfsetospeed(&tio, sp);
 *   7. 读超时交给 select，所以这里设 tio.c_cc[VMIN] = 0; tio.c_cc[VTIME] = 0;
 *   8. tcsetattr(fd, TCSANOW, &tio) 生效，再 tcflush(fd, TCIOFLUSH) 清掉残留
 *
 * 返回 0 成功，-1 失败（保留 errno）。
 * 自查：如果漏了 cfmakeraw，测试程序会超时——这正是要你亲眼看到的坑。
 * ========================================================== */
static int uart_configure(int fd, int baud)
{
    (void)fd;
    (void)baud;
    errno = ENOSYS; /* 未实现 */
    return -1;
}

int uart_open(const char *path, int baud)
{
    speed_t sp = baud_to_speed(baud);
    if (sp == 0) {
        errno = EINVAL;
        return -1;
    }

    /* 不加 O_NONBLOCK：阻塞模式 + select 超时，语义最清楚。 */
    int fd = open(path, O_RDWR | O_NOCTTY);
    if (fd < 0)
        return -1;

    if (uart_configure(fd, baud) < 0) {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

ssize_t uart_write_all(int fd, const void *buf, size_t n)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t off = 0;

    while (off < n) {
        ssize_t w = write(fd, p + off, n - off);
        if (w < 0) {
            if (errno == EINTR)
                continue; /* 被信号打断，重试即可 */
            return -1;
        }
        if (w == 0)
            break; /* 理论上不会发生；防死循环 */
        off += (size_t)w;
    }
    return (ssize_t)off;
}

/* ==================== 需要你实现（2/2） ====================
 * 目标：最多等 timeout_ms 毫秒，读一次。
 *
 * 提示：
 *   1. fd_set rfds; FD_ZERO(&rfds); FD_SET(fd, &rfds);
 *   2. struct timeval tv; tv.tv_sec = timeout_ms / 1000;
 *      tv.tv_usec = (timeout_ms % 1000) * 1000;
 *   3. int r = select(fd + 1, &rfds, NULL, NULL, &tv);
 *      r < 0 且 errno==EINTR → 重试；r < 0 其它 → 返回 -1
 *      r == 0 → 超时，返回 0
 *      r > 0 → read(fd, buf, n)，返回值原样返回（EINTR 重试）
 *
 * 为什么不用 termios 的 VTIME：粒度 100ms，对毫秒级回包太粗。
 * ========================================================== */
ssize_t uart_read_timeout(int fd, void *buf, size_t n, int timeout_ms)
{
    (void)fd;
    (void)buf;
    (void)n;
    (void)timeout_ms;
    errno = ENOSYS; /* 未实现 */
    return -1;
}

int uart_flush(int fd)
{
    if (tcflush(fd, TCIOFLUSH) < 0)
        return -1;
    return tcdrain(fd); /* 等最后一个字节真正离开移位寄存器 */
}

void uart_close(int fd)
{
    if (fd >= 0)
        close(fd);
}
