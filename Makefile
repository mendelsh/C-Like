CC     ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -g

SRC = $(wildcard src/*.c)
BIN = build/clc

$(BIN): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $(SRC)

build:
	mkdir -p build

test: $(BIN)
	sh tests/run.sh

clean:
	rm -rf build

.PHONY: test clean
