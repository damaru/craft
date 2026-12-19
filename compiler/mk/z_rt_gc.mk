# M8 Boehm GC adapter archive (libsc_gc_boehm.a), built when bdw-gc is present.

RT_HAS_BOEHM := $(shell printf '#include <gc/gc.h>\nint sc_gc_probe;\n' | $(CC) -std=c11 -fsyntax-only -x c - >/dev/null 2>&1 && printf 1 || printf 0)
RT_GC_BOEHM_SRC := $(sort $(wildcard runtime/gc/boehm/*.c))

ifeq ($(RT_HAS_BOEHM),1)
$(call sc_rt_archive,gc_boehm,$(RT_GC_BOEHM_SRC),-std=c11 -D_POSIX_C_SOURCE=200809L)
ALL_TARGETS += $(RT_B)/libsc_gc_boehm.a

$(RT_B)/test_gc_boehm: tests/runtime/test_gc_boehm.c $(RT_B)/libsc_gc_boehm.a $(RT_B)/libsc_trap.a $(RT_B)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RTFLAGS) -std=c11 -D_POSIX_C_SOURCE=200809L $(RT_INC) $< \
	    $(RT_B)/libsc_gc_boehm.a $(RT_B)/libsc_trap.a $(RT_B)/libsc_platform.a -lgc -lpthread -o $@

.PHONY: test-rt-gc
test-rt-gc: $(RT_B)/test_gc_boehm
	@echo "RUN  test_gc_boehm"
	@$(RT_B)/test_gc_boehm
else
.PHONY: test-rt-gc
test-rt-gc:
	@echo "SKIP test_gc_boehm (bdw-gc headers not installed)"
endif

TEST_TARGETS += test-rt-gc
