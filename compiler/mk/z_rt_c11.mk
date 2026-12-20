# M8 C11 <threads.h> thread binding archive (libsc_thread_c11.a, ISS-758).

RT_THREAD_C11_SRC := $(sort $(wildcard runtime/thread/c11/*.c))

$(call sc_rt_archive,thread_c11,$(RT_THREAD_C11_SRC),-std=c11 -Iruntime/thread/c11)

ifneq ($(strip $(RT_THREAD_C11_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_thread_c11.a
endif

$(RT_SAN)/test_thread_c11: tests/runtime/test_thread_c11.c $(RT_SAN)/libsc_thread_c11.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) -std=c11 $(RT_INC) -Iruntime/thread/c11 $< \
	    $(RT_SAN)/libsc_thread_c11.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a -lpthread -o $@

.PHONY: test-rt-thread-c11
test-rt-thread-c11: $(RT_SAN)/test_thread_c11
	@echo "RUN  test_thread_c11"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_thread_c11

TEST_TARGETS += test-rt-thread-c11
