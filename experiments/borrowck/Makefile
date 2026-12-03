CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g

all: build/borrowck

build/borrowck: src/borrowck.c
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $<

test: build/borrowck
	sh tests/run.sh build/borrowck tests/stage1

clean:
	rm -rf build

.PHONY: all test clean
