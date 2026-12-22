# M10d `craft test` isolated runner archive (libsc_testrun.a).

RT_TESTRUN_SRC := $(sort $(wildcard runtime/testrun/*.c))

$(call sc_rt_archive,testrun,$(RT_TESTRUN_SRC),-D_POSIX_C_SOURCE=200809L)

ifneq ($(strip $(RT_TESTRUN_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_testrun.a
endif

$(RT_SAN)/test_testrun: tests/runtime/test_testrun.c $(RT_SAN)/libsc_testrun.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) -D_POSIX_C_SOURCE=200809L $(RT_INC) $< \
	    $(RT_SAN)/libsc_testrun.a -o $@

.PHONY: test-rt-testrun
test-rt-testrun: $(RT_SAN)/test_testrun
	@echo "RUN  test_testrun"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_testrun

TEST_TARGETS += test-rt-testrun
