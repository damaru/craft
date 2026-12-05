CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2 -g

SRC = src/lexer.c src/parser.c src/ast.c src/types.c src/check.c src/lower.c src/vm.c src/ct.c \
      src/oblig.c src/borrow_oblig.c src/range_oblig.c src/laws.c src/obcheck.c src/main.c
OBJ = $(SRC:src/%.c=build/obj/%.o)
HDR = $(wildcard src/*.h)

.PHONY: build test clean

build: build/safec

build/safec: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

build/obj/%.o: src/%.c $(HDR)
	@mkdir -p build/obj
	$(CC) $(CFLAGS) -c -o $@ $<

test: build
	SAFEC=$(CURDIR)/build/safec sh tests/m1/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m2/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m3/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m4/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m5/stage1/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m5/laws/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m5/range/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/m5/loop/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/gate/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/variadic/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/matchb/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/stdname/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/safecat/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/moves/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/arith/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/div/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/laws/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/s4/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/ptrstr/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/arrays/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/s12/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/review4/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/review5/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/spec3/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/review6/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/q41/run.sh
	SAFEC=$(CURDIR)/build/safec sh tests/grammar/run.sh
	sh tests/san/run.sh
	sh ../check-examples.sh

clean:
	rm -rf build

.PHONY: check-examples
check-examples: build
	sh ../check-examples.sh
