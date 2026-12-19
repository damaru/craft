# M10a Dyn and JSON C99 runtime archives (libsc_dyn.a, libsc_json.a).
# Uses M6's sc_rt_archive from mk/runtime.mk.

RT_DYN_SRC := $(sort $(wildcard runtime/dyn/*.c))
RT_JSON_SRC := $(sort $(wildcard runtime/json/*.c))

$(call sc_rt_archive,dyn,$(RT_DYN_SRC),-Iruntime/dyn)
$(call sc_rt_archive,json,$(RT_JSON_SRC),-Iruntime/dyn)

ifneq ($(strip $(RT_DYN_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_dyn.a
endif
ifneq ($(strip $(RT_JSON_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_json.a
endif

$(RT_SAN)/test_dyn: tests/runtime/test_dyn.c $(RT_SAN)/libsc_dyn.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_INC) $< \
	    $(RT_SAN)/libsc_dyn.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a -o $@

$(RT_SAN)/test_json: tests/runtime/test_json.c $(RT_SAN)/libsc_json.a $(RT_SAN)/libsc_dyn.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_INC) $< \
	    $(RT_SAN)/libsc_json.a $(RT_SAN)/libsc_dyn.a $(RT_SAN)/libsc_trap.a $(RT_SAN)/libsc_platform.a -lm -o $@

.PHONY: test-rt-dyn test-rt-json
test-rt-dyn: $(RT_SAN)/test_dyn
	@echo "RUN  test_dyn"
	@ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_dyn

test-rt-json: $(RT_SAN)/test_json
	@echo "RUN  test_json"
	@ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 $(RT_SAN)/test_json

TEST_TARGETS += test-rt-dyn test-rt-json
