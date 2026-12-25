CC ?= cc
AR ?= ar
B ?= build
OPT ?= -O0
SAN ?= -fsanitize=address,undefined -fno-sanitize-recover=all
# The installed toolchain is a release build: it is much faster than the
# sanitizer-instrumented development compiler. Keep the dev `craft` at $(B)
# for tests; build/copy an optimized compiler under $(B)/release for install.
RELEASE_B := $(B)/release
RELEASE_OPT ?= -O2
RELEASE_SAN ?=

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -g $(OPT) $(SAN) -Isrc -Isrc/base -MMD -MP
LDFLAGS = $(SAN)

# Repository root and sanitizer options, exported to the scripts and test
# binaries that the targets below run.
CRAFT_REPO := $(abspath ..)
ASAN_OPTIONS = detect_leaks=1:quarantine_size_mb=16
UBSAN_OPTIONS = halt_on_error=1
export CRAFT_REPO ASAN_OPTIONS UBSAN_OPTIONS

LIBBASE = $(B)/libbase.a
LIBCOMP = $(B)/libcomp.a

TEST_TARGETS =
ALL_TARGETS =

SRC_ALL  := $(wildcard src/*/*.c)
SRC_BASE := $(wildcard src/base/*.c)
SRC_COMP := $(filter-out src/driver/main.c,$(filter-out $(SRC_BASE),$(SRC_ALL)))

BASE_OBJ := $(patsubst src/%.c,$(B)/obj/%.o,$(SRC_BASE))
COMP_OBJ := $(patsubst src/%.c,$(B)/obj/%.o,$(SRC_COMP))
BUILD_ID_SRC := $(B)/gen/build_id.c
BUILD_ID_OBJ := $(B)/obj/gen/build_id.o
COMP_OBJ += $(BUILD_ID_OBJ)
CRAFT_OBJ := $(B)/obj/driver/main.o

# ar keys members by basename, and basenames may repeat across directories,
# so each object is staged under a <dir>__<name>.o member name.
member = $(B)/ar/$(notdir $(patsubst %/,%,$(dir $(1))))__$(basename $(notdir $(1))).o
BASE_MEM := $(foreach o,$(BASE_OBJ),$(call member,$(o)))
COMP_MEM := $(foreach o,$(COMP_OBJ),$(call member,$(o)))

all: $(LIBBASE) $(LIBCOMP) $(B)/craft

$(B)/obj/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_ID_SRC): $(SRC_ALL) $(wildcard src/*/*.h) tools/gen_build_id.sh FORCE
	@mkdir -p $(@D)
	CRAFT_PROFILE="$(notdir $(CC)) $(OPT) $(SAN)" sh tools/gen_build_id.sh "$@"

$(BUILD_ID_OBJ): $(BUILD_ID_SRC)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

FORCE:

define MEMBER_RULE
$(call member,$(1)): $(1)
	@mkdir -p $$(@D)
	cp -f $$< $$@
endef

$(foreach o,$(BASE_OBJ) $(COMP_OBJ),$(eval $(call MEMBER_RULE,$(o))))

$(LIBBASE): $(BASE_MEM)
	@mkdir -p $(@D)
	@rm -f $@
	$(AR) rcs $@ $^

$(LIBCOMP): $(COMP_MEM)
	@mkdir -p $(@D)
	@rm -f $@
	$(AR) rcs $@ $^

$(B)/craft: $(CRAFT_OBJ) $(LIBCOMP) $(LIBBASE)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CRAFT_OBJ) $(LIBCOMP) $(LIBBASE) $(LDFLAGS) -o $@

# ---- Unit tests ----

UNIT_SRC := $(wildcard tests/unit/test_*.c)
UNIT_BIN := $(patsubst tests/unit/%.c,$(B)/unit/%,$(UNIT_SRC))

# ONLY=test_X restricts test-unit to that one test (both build and run).
ifeq ($(ONLY),)
UNIT_BINS := $(UNIT_BIN)
UNIT_NAMES := $(notdir $(UNIT_BIN))
else
UNIT_BINS := $(addprefix $(B)/unit/,$(ONLY))
UNIT_NAMES := $(ONLY)
endif

$(B)/unit/%: tests/unit/%.c tests/unit/harness.h $(LIBCOMP) $(LIBBASE)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(LIBCOMP) $(LIBBASE) $(LDFLAGS) -o $@

test-unit: $(UNIT_BINS)
	@rc=0; \
	for t in $(UNIT_NAMES); do \
	  printf 'RUN  %s\n' "$$t"; \
	  if $(B)/unit/$$t; then printf 'PASS %s\n' "$$t"; else printf 'FAIL %s\n' "$$t"; rc=1; fi; \
	done; \
	exit $$rc

# test-conf's native, stdlib and emitted-C areas link libcraft.a out of $(B), so the
# library is a prerequisite here as it already is for test-cli: a `make -j`
# would otherwise start the suite before libcraft.a exists.
test-conf: $(B)/craft libcraft
	sh tests/run.sh --selftest
	sh tests/run.sh

qcheck:
	sh tests/qcheck.sh

spec-check:
	sh $(CRAFT_REPO)/spec/check.sh

qindex:
	QINDEX=1 sh tests/qcheck.sh

test-cli: $(B)/craft libcraft
	sh tests/cli/run.sh
	bash tests/cli/build.sh

test: test-unit test-conf test-cli
	@echo "test: all targets passed ($^)"

# Runs every test-rt-* target listed in TEST_TARGETS; green when there are none.
test-rt:
	@rc=0; \
	for t in $(filter test-rt-%,$(TEST_TARGETS)); do \
	  $(MAKE) $$t || rc=1; \
	done; \
	exit $$rc

# ---- Release compiler / Install ----
release:
	@mkdir -p "$(RELEASE_B)"
	$(MAKE) B="$(RELEASE_B)" OPT="$(RELEASE_OPT)" SAN="$(RELEASE_SAN)" "$(RELEASE_B)/craft"

# ---- Install ----
# Default: ~/.local/bin/craft plus ~/.local/lib/craft/{std,prelude,runtime,targets,rt}.
# `make install PREFIX=/some/prefix DESTDIR=/staging` stages into
# /staging/some/prefix.  The installed layout is discovered by paths.c through
# the executable's ../lib/craft directory; no CRAFT_HOME is required.
PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
LIBDIR ?= $(PREFIX)/lib/craft
DESTDIR ?=
INSTALL_BIN := $(DESTDIR)$(BINDIR)
INSTALL_LIB := $(DESTDIR)$(LIBDIR)

install: release libcraft
	@mkdir -p "$(INSTALL_BIN)" "$(INSTALL_LIB)/std" "$(INSTALL_LIB)/prelude" \
	           "$(INSTALL_LIB)/runtime" "$(INSTALL_LIB)/targets" "$(INSTALL_LIB)/rt"
	@rm -f "$(INSTALL_BIN)/craft"
	@cp "$(RELEASE_B)/craft" "$(INSTALL_BIN)/craft"
	@chmod 755 "$(INSTALL_BIN)/craft"
	@cp std/*.craft "$(INSTALL_LIB)/std/"
	@cp prelude/*.craft "$(INSTALL_LIB)/prelude/"
	@cp -R runtime/. "$(INSTALL_LIB)/runtime/"
	@cp targets/*.target "$(INSTALL_LIB)/targets/"
	@cp "$(B)"/rt/*.a "$(INSTALL_LIB)/rt/" 2>/dev/null || true
	@if [ -f "$(LIBSC)" ]; then cp "$(LIBSC)" "$(INSTALL_LIB)/rt/libcraft.a"; fi
	@printf 'installed craft to %s\n' "$(INSTALL_BIN)/craft"
	@printf 'installed std/prelude/runtime/targets under %s\n' "$(INSTALL_LIB)"

.PHONY: all clean test-unit test-conf test-cli qcheck qindex spec-check test test-rt release install

-include $(BASE_OBJ:.o=.d) $(COMP_OBJ:.o=.d) $(CRAFT_OBJ:.o=.d)
-include $(UNIT_BIN:%=%.d)
-include mk/*.mk

# Fragments append their extra build and test targets here; these rules are
# after the include so the variables are complete when make reads them.
all: $(ALL_TARGETS)
test: $(TEST_TARGETS)
