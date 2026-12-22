# Syntax library helpers (M1): the craftparse tool, a header self-check and the
# grammar script tests.  src/syntax/*.c are picked up by libcomp.a already.

CRAFTPARSE :=
ifneq ($(wildcard tools/craftparse.c),)
ALL_TARGETS += $(B)/tools/craftparse

$(B)/tools/craftparse: tools/craftparse.c $(LIBCOMP) $(LIBBASE)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(LIBCOMP) $(LIBBASE) $(LDFLAGS) -o $@
CRAFTPARSE := $(B)/tools/craftparse
endif

HDRS := $(wildcard src/*/*.h)

# Compiles every header on its own, with its own directory on the search path
# for the bare-name includes the include rule allows.
hdrcheck:
	@mkdir -p $(B)
	@set -e; for h in $(HDRS); do \
	  printf 'check %s\n' "$$h"; \
	  printf '#include "%s"\nint sc_hdrcheck_dummy;\n' "$$(basename "$$h")" > $(B)/hdrcheck.c; \
	  $(CC) $(CFLAGS) -I$$(dirname "$$h") -MMD -MF $(B)/hdrcheck.d -fsyntax-only $(B)/hdrcheck.c; \
	done

TEST_TARGETS += test-syntax-scripts

# The grammar scripts drive $(B)/craft and skip silently when it is missing, so
# the compiler is a prerequisite: under `make -j test` they would otherwise run
# against a binary that has not been linked yet and report a skip as a pass.
# $(B)/tools/craftparse is this area's parser tool; it is built with `all`, and
# naming it here keeps `make test` alone from running the grammar scripts with
# no tool for a reviewer to check them against.
test-syntax-scripts: $(B)/craft $(CRAFTPARSE)
	@if [ -f tests/grammar/examples.sh ]; then sh tests/grammar/examples.sh; fi
	@if [ -f tests/grammar/trunc.sh ]; then sh tests/grammar/trunc.sh; fi

.PHONY: hdrcheck test-syntax-scripts
