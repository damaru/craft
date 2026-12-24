# M8 standalone CORE-MATH transcendental archive (libsc_math_core.a, ISS-758).

RT_MATH_CORE_SRC := $(sort $(wildcard runtime/math/core/*.c))

$(call sc_rt_archive,math_core,$(RT_MATH_CORE_SRC),-ffp-contract=off -fno-builtin)

ifneq ($(strip $(RT_MATH_CORE_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_math_core.a
endif

$(RT_SAN)/test_math_core: tests/runtime/test_math_core.c $(RT_SAN)/libsc_math_core.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) -ffp-contract=off -fno-builtin $(RT_INC) $< \
	    $(RT_SAN)/libsc_math_core.a -lm -o $@

.PHONY: test-rt-math-core
test-rt-math-core: $(RT_SAN)/test_math_core
	@echo "RUN  test_math_core"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_math_core

TEST_TARGETS += test-rt-math-core
