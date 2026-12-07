CC ?= cc
SAN = -fsanitize=address,undefined
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -g $(SAN)
SRC = $(wildcard src/base/*.c)
OBJ = $(patsubst src/base/%.c,build/base/%.o,$(SRC))
TESTS = $(patsubst tests/unit/%.c,build/%,$(wildcard tests/unit/test_*.c))

all: build/libbase.a

build/libbase.a: $(OBJ)
	@mkdir -p $(@D)
	rm -f $@
	ar rcs $@ $^

build/base/%.o: src/base/%.c $(wildcard src/base/*.h)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/%: tests/unit/%.c tests/unit/harness.h build/libbase.a
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Isrc/base $< build/libbase.a -o $@

test: $(TESTS)
	@set -e; n=0; for t in $(TESTS); do echo "run $$t"; ./$$t; n=$$((n+1)); done; echo "$$n tests"

clean:
	rm -rf build

.PHONY: all test clean
