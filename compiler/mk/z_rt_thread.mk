# M8 POSIX thread binding archive (libsc_thread_posix.a).
# Uses M6's sc_rt_archive (including automatic -DSC_W=8|16|32|64 for atomic_*.c).

RT_THREAD_POSIX_SRC := $(sort $(wildcard runtime/thread/posix/*.c))

$(call sc_rt_archive,thread_posix,$(RT_THREAD_POSIX_SRC),-std=c11 -D_POSIX_C_SOURCE=200809L -Iruntime/thread/posix)

ifneq ($(strip $(RT_THREAD_POSIX_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_thread_posix.a
endif

$(RT_SAN)/test_thread_posix: tests/runtime/test_thread_posix.c $(RT_SAN)/libsc_thread_posix.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) -std=c11 -D_POSIX_C_SOURCE=200809L $(RT_INC) -Iruntime/thread/posix $< \
	    $(RT_SAN)/libsc_thread_posix.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a -lpthread -o $@

.PHONY: test-rt-thread-posix
test-rt-thread-posix: $(RT_SAN)/test_thread_posix
	@echo "RUN  test_thread_posix"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_thread_posix

TEST_TARGETS += test-rt-thread-posix
