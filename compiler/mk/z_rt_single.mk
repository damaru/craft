# M9d `single` thread binding runtime test (archive built by mk/runtime.mk).

$(RT_SAN)/test_thread_single: tests/runtime/test_thread_single.c $(RT_SAN)/libsc_thread_single.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_INC) -Iruntime/thread/single $< \
	    $(RT_SAN)/libsc_thread_single.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a -o $@

.PHONY: test-rt-thread-single
test-rt-thread-single: $(RT_SAN)/test_thread_single
	@echo "RUN  test_thread_single"
	@ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_thread_single

TEST_TARGETS += test-rt-thread-single
