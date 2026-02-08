CC      = gcc
CFLAGS  = -std=gnu11 -Wall -Wextra -Iinclude
LDFLAGS = -lm
SRCS    = $(wildcard src/*.c)
HDRS    = $(wildcard include/*.h)
BIN     = bin/benchmark

RELEASE_FLAGS = -O3 -march=native -ffast-math
DEBUG_FLAGS   = -g -O0 -DDEBUG

.PHONY: release debug clean perf

release: CFLAGS += $(RELEASE_FLAGS)
release: $(BIN)

debug: CFLAGS += $(DEBUG_FLAGS)
debug: $(BIN)

$(BIN): $(SRCS) $(HDRS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@

clean:
	rm -rf bin