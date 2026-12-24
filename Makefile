# Convenience forwarding targets; the compiler build lives in compiler/.
.PHONY: all build install clean test test-unit test-conf test-cli

CRAFT_MAKE = $(MAKE) -C compiler

all:
	$(CRAFT_MAKE)

build:
	$(CRAFT_MAKE) build

install:
	$(CRAFT_MAKE) install

clean:
	$(CRAFT_MAKE) clean

test:
	$(CRAFT_MAKE) test

test-unit:
	$(CRAFT_MAKE) test-unit

test-conf:
	$(CRAFT_MAKE) test-conf

test-cli:
	$(CRAFT_MAKE) test-cli
