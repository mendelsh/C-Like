# clc is written in c-like (src/*.c-l). To build it from nothing:
#
#   stage 0  bootstrap/*.c (kept in git: clc's C, written by clc) -> build/clc0
#   stage 1  build/clc0 compiles src/*.c-l -> build/stage1/*.c -> build/clc
#
# build/clc is the compiler. Its headers (src/*.h) stay C: the C code
# clc writes includes them.
#
#   make             build/clc
#   make test        all tests (also: clc compiles itself to the same C)
#   make bootstrap   bootstrap/*.c written again from src/*.c-l (do it now
#                    and then, when the language clc is written in changes)
#   make new         build/clc-new, the new clc (clc/*.c-l, being written:
#                    plan.c-l step 59)

CC     ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -g

CLS    = $(wildcard src/*.c-l)
HDR    = $(wildcard src/*.h)
BOOT   = $(wildcard bootstrap/*.c)
STAGE1 = $(patsubst src/%.c-l,build/stage1/%.c,$(CLS))
BIN    = build/clc

$(BIN): $(STAGE1) $(HDR)
	$(CC) $(CFLAGS) -I src -o $@ $(STAGE1)

# stage 0: the C in bootstrap/
build/clc0: $(BOOT) $(HDR) | build
	$(CC) $(CFLAGS) -I src -o $@ $(BOOT)

# stage 1: each c-like source to C (CLC_HOME: clc0 finds std/ here)
build/stage1/%.c: src/%.c-l build/clc0 $(HDR) | build/stage1
	CLC_HOME=. build/clc0 -emit-c -o $@ $<

# the new clc, compiled by the old one
NEW = $(wildcard clc/*.c-l clc/*/*.c-l)

build/clc-new: $(NEW) $(BIN)
	CLC_HOME=. $(BIN) -O2 clc/clc.c-l -o $@

new: build/clc-new

build build/stage1:
	mkdir -p $@

test: $(BIN)
	sh tests/run.sh

# bootstrap/ from the current sources, by the current compiler
bootstrap: $(BIN)
	for f in $(CLS); do \
	    b=$$(basename $$f .c-l); \
	    CLC_HOME=. $(BIN) -emit-c -o bootstrap/$$b.c $$f || exit 1; \
	done

clean:
	rm -rf build

.PHONY: test clean bootstrap new
