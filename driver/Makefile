CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2 -g
BUILD   := build
BIN     := $(BUILD)/t1_5_pty_loopback

all: $(BIN)

$(BIN): uart_port.c tests/t1_5_pty_loopback.c uart_port.h | $(BUILD)
	$(CC) $(CFLAGS) -I. -o $@ uart_port.c tests/t1_5_pty_loopback.c

$(BUILD):
	mkdir -p $(BUILD)

test: $(BIN)
	./$(BIN)

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
