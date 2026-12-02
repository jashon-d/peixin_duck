/*
 * uart_port.h —— 串口字节管道（T1.5）
 *
 * 这一层只负责“把字节透明地送出去、按超时收回来”，不含任何舵机协议。
 * 协议（帧头/ID/长度/校验）是下一层 T1.6/T1.7 的事。
 */
#ifndef UART_PORT_H
#define UART_PORT_H

#include <stddef.h>
#include <sys/types.h>

/* 打开并配置串口：raw 模式、8 数据位、无校验、1 停止位、无流控。
 * path: 设备路径，如 "/dev/ttyS3"；PC 自测时传 pty 的从端路径。
 * baud: 波特率，如 1000000。
 * 返回文件描述符；失败返回 -1 并设置 errno。 */
int uart_open(const char *path, int baud);

/* 写满 n 字节。底层 write 可能只写一部分，或被信号打断（EINTR），
 * 必须循环直到写完。返回实际写入字节数；失败返回 -1。 */
ssize_t uart_write_all(int fd, const void *buf, size_t n);

/* 带超时读取：最多等 timeout_ms 毫秒。
 * 返回 >0 = 读到的字节数；0 = 超时；-1 = 出错。
 * 注意：一次 read 不保证读满一帧，调用方负责按协议拼帧。 */
ssize_t uart_read_timeout(int fd, void *buf, size_t n, int timeout_ms);

/* 清空收发缓冲，并等待发送移位寄存器真正发完（tcdrain）。
 * 半双工时切方向前必须调用，否则会截断最后一个字节。 */
int uart_flush(int fd);

/* 关闭串口。 */
void uart_close(int fd);

#endif /* UART_PORT_H */
