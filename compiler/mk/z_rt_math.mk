# M8 math runtime archives (libsc_math_exact.a and libsc_math_system.a).
# Uses M6's sc_rt_archive from mk/runtime.mk.

RT_MATH_EXACT_SRC := $(sort $(wildcard runtime/math/exact/*.c))
RT_MATH_SYSTEM_SRC := $(sort $(wildcard runtime/math/system/*.c))

RT_MATH_FLAGS := -ffp-contract=off -fno-builtin

$(call sc_rt_archive,math_exact,$(RT_MATH_EXACT_SRC),$(RT_MATH_FLAGS) -Iruntime/math/exact)
$(call sc_rt_archive,math_system,$(RT_MATH_SYSTEM_SRC),$(RT_MATH_FLAGS))

ifneq ($(strip $(RT_MATH_EXACT_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_math_exact.a
endif
ifneq ($(strip $(RT_MATH_SYSTEM_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_math_system.a
endif

$(RT_SAN)/test_math: tests/runtime/test_math.c $(RT_SAN)/libsc_math_exact.a $(RT_SAN)/libsc_math_system.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) -ffp-contract=off -fno-builtin $(RT_INC) $< \
	    $(RT_SAN)/libsc_math_exact.a $(RT_SAN)/libsc_math_system.a -lm -o $@

.PHONY: test-rt-math
test-rt-math: $(RT_SAN)/test_math
	@echo "RUN  test_math"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_math

TEST_TARGETS += test-rt-math
