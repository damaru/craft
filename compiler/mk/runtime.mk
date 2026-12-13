# Native runtime (slice n01): compiler/runtime/*.c -> $(B)/libsafec.a.
# The library is linked by generated programs, so it is kept out of `all`;
# `build` and the native driver pull it in.

LIBSC := $(B)/libsafec.a
RT_SRC := $(wildcard runtime/*.c)
RT_OBJ := $(patsubst runtime/%.c,$(B)/rt/%.o,$(RT_SRC))
# libsafec.a is linked into ordinary programs by `safec build`, so it must
# not require the development sanitizer runtime.  Keep the instrumentation in
# the compiler and its tests, not in the library handed to generated code.
RT_CFLAGS := $(filter-out $(SAN),$(CFLAGS))

$(B)/rt/%.o: runtime/%.c
	@mkdir -p $(@D)
	$(CC) $(RT_CFLAGS) -c $< -o $@

$(LIBSC): $(RT_OBJ)
	@mkdir -p $(@D)
	@rm -f $@
	$(AR) rcs $@ $^

libsafec: $(LIBSC)

build: all libsafec

# test_rt exercises the runtime directly, so it links libsafec.a instead of the
# compiler libraries and needs runtime/ on its include path.
$(B)/unit/test_rt: tests/unit/test_rt.c tests/unit/harness.h $(LIBSC)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Iruntime $< $(LIBSC) $(LDFLAGS) -o $@

hdrcheck: hdrcheck-runtime
hdrcheck-runtime:
	@mkdir -p $(B)
	@set -e; for h in $(wildcard runtime/*.h); do \
	  printf 'check %s\n' "$$h"; \
	  printf '#include "%s"\nint sc_hdrcheck_dummy;\n' "$$(basename "$$h")" > $(B)/hdrcheck-rt.c; \
	  $(CC) $(CFLAGS) -MF $(B)/hdrcheck-rt.d -Iruntime -fsyntax-only $(B)/hdrcheck-rt.c; \
	done

.PHONY: libsafec build hdrcheck-runtime

-include $(RT_OBJ:.o=.d)
