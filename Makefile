# clc is written in c-like (clc/*.c-l, clc/*/*.c-l). To build it from
# nothing:
#
#   stage 0  bootstrap/clc.c (kept in git: clc's C, written by clc) -> build/clc0
#   stage 1  build/clc0 compiles clc/clc.c-l -> build/stage1/clc.c -> build/clc
#
#   make             build/clc
#   make test        all tests (also: clc compiles itself to the same C)
#   make std         all of std compiled into clc's cache (after a new clc or a
#                    change in std: the next program doesn't wait for it)
#   make examples    the programs in examples/ (nbody: N bodies on the GPU;
#                    triangle: the smallest gpu.draw; texture: a picture on a
#                    square; cube: a lit cube drawn by the GPU, saved as a .bmp;
#                    window: the cube in a window, turned by the keys)
#   make zed         build/zed, to install in the Zed editor (docs/editor.md)
#   make bootstrap   bootstrap/clc.c written again from clc/ (do it now and
#                    then, when the language clc is written in changes)

CC     ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -g
OPT    ?= -O2

SRC = $(wildcard clc/*.c-l clc/*/*.c-l std/*.c-l)
BIN = build/clc

$(BIN): build/stage1/clc.c
	$(CC) $(CFLAGS) $(OPT) -o $@ $<

# stage 0: the C in bootstrap/ (not optimized: it only runs once)
build/clc0: bootstrap/clc.c | build
	$(CC) $(CFLAGS) -o $@ $<

# stage 1: clc's sources to C (CLC_HOME: clc0 finds std/ here)
build/stage1/clc.c: $(SRC) build/clc0 | build/stage1
	CLC_HOME=. build/clc0 -emit-c -o $@ clc/clc.c-l

build build/stage1:
	mkdir -p $@

# the test runner (tests/runner/): built by clc, runs everything at once
build/runtests: tests/runner/runner.c-l tests/runner/proc.c-l tests/runner/lsp.c-l $(BIN)
	CLC_HOME=. $(BIN) -O2 -pthread -o $@ tests/runner/runner.c-l

test: build/runtests
	build/runtests $(T)

# (no CLC_HOME: as a program's build finds std, its cache is the same)
std: $(BIN)
	$(BIN) -o build/std_all tests/std_all.c-l

# the extension for the Zed editor, as Zed installs it
zed:
	sh editors/zed/prepare.sh

# examples/: each program built (not run: some need a GPU); examples/nbody
# then runs as examples/nbody [bodies] [steps]
EXAMPLES := $(patsubst %.c-l,%,$(wildcard examples/*.c-l))
examples: $(EXAMPLES)
examples/%: examples/%.c-l $(BIN)
	CLC_HOME=. $(BIN) -O2 -o $@ $<

# bootstrap/ from the current sources, by the current compiler (the #line
# paths of std/ without this folder: the file is the same everywhere)
bootstrap: $(BIN)
	CLC_HOME=. $(BIN) -emit-c -o build/bootstrap.c clc/clc.c-l
	sed 's|^#line \([0-9]*\) "$(CURDIR)/|#line \1 "|' build/bootstrap.c > bootstrap/clc.c

clean:
	rm -rf build

.PHONY: test clean bootstrap examples std zed
