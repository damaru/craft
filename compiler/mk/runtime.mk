# libcraft build (M6r1): archives under $(B)/rt from explicit source lists.
# Archive names follow the binding contract: libsc_<family>.a for families
# without a binding, libsc_<family>_<binding>.a for a bound family.  Every
# archive lists its own sources; there is no implicit common/ fold.  M8 and
# M9 add mk/rt_*.mk fragments that call sc_rt_archive with their source lists.

RTFLAGS := -std=c99 -Wall -Wextra -pedantic -Werror -O2 -g
RT_SANITIZE := -fsanitize=address,undefined -fno-sanitize-recover=all
RT_SANFLAGS := $(RTFLAGS) $(RT_SANITIZE)
RT_INC := -Iruntime/include
# -fno-tree-loop-distribute-patterns is a GCC flag; probe it so the freestanding
# mem functions build under compilers that reject it (D13: where supported).
RT_LOOP_DISTRIB := $(shell printf 'int sc_rt_probe;\n' | $(CC) -std=c99 -fno-tree-loop-distribute-patterns -fsyntax-only -x c - >/dev/null 2>&1 && printf '%s' -fno-tree-loop-distribute-patterns)
RT_MEM_FLAGS := -fno-builtin $(RT_LOOP_DISTRIB)
RT_B := $(B)/rt
RT_SAN := $(B)/rt-san

# _rt_obj_stem(SRC): the object stem for one source; atomic_*.c templates are
# instantiated once per width with -DSC_W=n.
_rt_obj_stem = $(if $(filter atomic_%.c,$(notdir $(1))),$(foreach w,8 16 32 64,$(basename $(notdir $(1))).$(w)),$(basename $(notdir $(1))))

# _rt_obj(NAME,SRC,ROOT): object path(s) for one source.
_rt_obj = $(foreach st,$(call _rt_obj_stem,$(2)),$(3)/obj/$(1)/$(st).o)

# _rt_rule(NAME,SRC,ROOT,STEM,FLAGS): one object rule.
define _rt_rule
$(3)/obj/$(1)/$(4).o: $(2)
	@mkdir -p $$(@D)
	$$(CC) $(5) $$(RT_INC) -c $$< -o $$@
endef

# _rt_archive(ARCHIVE,OBJS): one archive rule.
define _rt_archive
$(1): $(2)
	@mkdir -p $$(@D)
	@rm -f $$@
	$$(AR) rcs $$@ $$^
endef

# sc_rt_archive(NAME,SRCS,FLAGS): define release and sanitizer objects and
# archives for archive NAME.  SRCS is an explicit list.  FLAGS is appended to
# RTFLAGS (extra include or -D flags for this archive).
define sc_rt_archive
$(if $(strip $(2)),\
$(foreach s,$(2),\
  $(if $(filter atomic_%.c,$(notdir $(s))),\
    $(foreach w,8 16 32 64,\
      $(eval $(call _rt_rule,$(1),$(s),$(RT_B),$(basename $(notdir $(s))).$(w),$(RTFLAGS) $(3) -DSC_W=$(w)))\
      $(eval $(call _rt_rule,$(1),$(s),$(RT_SAN),$(basename $(notdir $(s))).$(w),$(RT_SANFLAGS) $(3) -DSC_W=$(w)))),\
    $(eval $(call _rt_rule,$(1),$(s),$(RT_B),$(basename $(notdir $(s))),$(RTFLAGS) $(3)))\
    $(eval $(call _rt_rule,$(1),$(s),$(RT_SAN),$(basename $(notdir $(s))),$(RT_SANFLAGS) $(3)))))\
$(eval $(call _rt_archive,$(RT_B)/libsc_$(1).a,$(foreach s,$(2),$(call _rt_obj,$(1),$(s),$(RT_B)))))\
$(eval $(call _rt_archive,$(RT_SAN)/libsc_$(1).a,$(foreach s,$(2),$(call _rt_obj,$(1),$(s),$(RT_SAN))))))
endef

# Explicit per-archive source lists.
RT_TRAP_SRC := $(wildcard runtime/trap/*.c)
RT_PLATFORM_SRC := $(wildcard runtime/platform/*.c)
RT_MEM_SRC := $(wildcard runtime/mem/*.c)
RT_THREAD_SINGLE_SRC := $(wildcard runtime/thread/single/*.c)
RT_OS_POSIX_SRC := $(wildcard runtime/os/posix/*.c) runtime/craft_poll.c
RT_OS_STDC_SRC := $(wildcard runtime/os/stdc/*.c) runtime/craft_poll.c

$(call sc_rt_archive,trap,$(RT_TRAP_SRC),)
$(call sc_rt_archive,platform,$(RT_PLATFORM_SRC),)
$(call sc_rt_archive,mem,$(RT_MEM_SRC),$(RT_MEM_FLAGS))
$(call sc_rt_archive,thread_single,$(RT_THREAD_SINGLE_SRC),-Iruntime/thread/single)
$(call sc_rt_archive,os_posix,$(RT_OS_POSIX_SRC),-D_DEFAULT_SOURCE -DSC_POLL_WAKE=1 -Iruntime/os/posix -Iruntime/thread/single)
$(call sc_rt_archive,os_stdc,$(RT_OS_STDC_SRC),-DSC_POLL_FALLBACK=1 -Iruntime/os/stdc -Iruntime/thread/single)

ifneq ($(strip $(RT_TRAP_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_trap.a
endif
ifneq ($(strip $(RT_PLATFORM_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_platform.a
endif
ifneq ($(strip $(RT_MEM_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_mem.a
endif
ifneq ($(strip $(RT_THREAD_SINGLE_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_thread_single.a
endif
ifneq ($(strip $(RT_OS_POSIX_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_os_posix.a
endif
ifneq ($(strip $(RT_OS_STDC_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_os_stdc.a
endif

RT_NUM_SRC := $(sort $(wildcard runtime/num/*.c))
$(call sc_rt_archive,num,$(RT_NUM_SRC),)

ifneq ($(strip $(RT_NUM_SRC)),)
ALL_TARGETS += $(RT_B)/libsc_num.a
endif

RT_ARCHIVES :=
ifneq ($(strip $(RT_TRAP_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_trap.a
endif
ifneq ($(strip $(RT_PLATFORM_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_platform.a
endif
ifneq ($(strip $(RT_MEM_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_mem.a
endif
ifneq ($(strip $(RT_THREAD_SINGLE_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_thread_single.a
endif
ifneq ($(strip $(RT_OS_POSIX_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_os_posix.a
endif
ifneq ($(strip $(RT_OS_STDC_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_os_stdc.a
endif

ifneq ($(strip $(RT_NUM_SRC)),)
RT_ARCHIVES += $(RT_B)/libsc_num.a
endif

rt-archives: $(RT_ARCHIVES)

# test_drv_init runs the generated sc_program_init against the single thread
# archive; make it a prerequisite so a clean test-unit run finds it.
ifneq ($(strip $(RT_THREAD_SINGLE_SRC)),)
$(B)/unit/test_drv_init: $(RT_B)/libsc_thread_single.a
endif

# ---- Runtime tests ----

# Tests compile their runtime sources with sanitizers into $(B)/rt-san/ and
# link the sanitizer archive of the family their name selects.
RT_SAN_CORE_LIBS := $(RT_SAN)/libsc_thread_single.a $(RT_SAN)/libsc_trap.a \
                    $(RT_SAN)/libsc_platform.a $(RT_SAN)/libsc_mem.a
RT_SAN_POSIX_LIBS := $(RT_SAN)/libsc_os_posix.a $(RT_SAN_CORE_LIBS)
RT_SAN_STDC_LIBS := $(RT_SAN)/libsc_os_stdc.a $(RT_SAN_CORE_LIBS)
RT_TEST_INC := $(RT_INC) -Iruntime/mem -Iruntime/thread/single
RT_TEST_POSIX_INC := $(RT_TEST_INC) -Iruntime/os/posix
RT_TEST_STDC_INC := $(RT_TEST_INC) -Iruntime/os/stdc

RT_CORE_TEST_SRC := $(wildcard tests/runtime/test_core_*.c) \
                    $(wildcard tests/runtime/test_single_hooks.c)
RT_OS_TEST_SRC := $(wildcard tests/runtime/test_posix_*.c tests/runtime/test_stdc_*.c)
RT_OS_SH_TEST_SRC := $(wildcard tests/runtime/test_posix_*.sh tests/runtime/test_stdc_*.sh)

ifneq ($(ONLY),)
RT_CORE_TEST_SRC := $(filter tests/runtime/$(ONLY).c,$(RT_CORE_TEST_SRC))
RT_OS_TEST_SRC := $(filter tests/runtime/$(ONLY).c,$(RT_OS_TEST_SRC))
RT_OS_SH_TEST_SRC := $(filter tests/runtime/$(ONLY).sh,$(RT_OS_SH_TEST_SRC))
endif

RT_CORE_BINS := $(patsubst tests/runtime/%.c,$(RT_SAN)/%,$(RT_CORE_TEST_SRC))
RT_OS_BINS := $(patsubst tests/runtime/%.c,$(RT_SAN)/%,$(RT_OS_TEST_SRC))
RT_CORE_TEST_NAMES := $(basename $(notdir $(RT_CORE_TEST_SRC)))
RT_OS_TEST_NAMES := $(basename $(notdir $(RT_OS_TEST_SRC)))
RT_OS_SH_TEST_NAMES := $(basename $(notdir $(RT_OS_SH_TEST_SRC)))

$(RT_SAN)/test_core_%: tests/runtime/test_core_%.c tests/runtime/rt.h $(RT_SAN_CORE_LIBS)
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_TEST_INC) $< $(RT_SAN_CORE_LIBS) $(RT_SANITIZE) $(LDFLAGS) -o $@

# The sanitizer runtime is linked ahead of the archives and exports its own
# memcpy/memmove/memset/memcmp, so the mem test must pull the whole member list
# explicitly to exercise the libsc_mem.a implementations rather than libasan's.
$(RT_SAN)/test_core_mem: tests/runtime/test_core_mem.c tests/runtime/rt.h $(RT_SAN_CORE_LIBS)
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_TEST_INC) $< \
	  $(filter-out $(RT_SAN)/libsc_mem.a,$(RT_SAN_CORE_LIBS)) \
	  -Wl,--whole-archive $(RT_SAN)/libsc_mem.a -Wl,--no-whole-archive \
	  $(RT_SANITIZE) $(LDFLAGS) -o $@

$(RT_SAN)/test_single_hooks: tests/runtime/test_single_hooks.c tests/runtime/rt.h $(RT_SAN_CORE_LIBS)
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_TEST_INC) $< $(RT_SAN_CORE_LIBS) $(RT_SANITIZE) $(LDFLAGS) -o $@

$(RT_SAN)/test_posix_%: tests/runtime/test_posix_%.c tests/runtime/rt.h $(RT_SAN_POSIX_LIBS)
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_TEST_POSIX_INC) $< $(RT_SAN_POSIX_LIBS) $(RT_SANITIZE) $(LDFLAGS) -lpthread -o $@

$(RT_SAN)/test_stdc_%: tests/runtime/test_stdc_%.c tests/runtime/rt.h $(RT_SAN_STDC_LIBS)
	@mkdir -p $(@D)
	$(CC) $(RT_SANFLAGS) $(RT_TEST_STDC_INC) $< $(RT_SAN_STDC_LIBS) $(RT_SANITIZE) $(LDFLAGS) -o $@

TEST_TARGETS += test-rt-core
ifneq ($(strip $(RT_OS_TEST_SRC) $(RT_OS_SH_TEST_SRC)),)
TEST_TARGETS += test-rt-os
endif

test-rt-core: $(RT_CORE_BINS)
	@rc=0; \
	for t in $(RT_CORE_TEST_NAMES); do \
	  printf 'RUN  %s\n' "$$t"; \
	  if $(RT_SAN)/$$t; then printf 'PASS %s\n' "$$t"; else printf 'FAIL %s\n' "$$t"; rc=1; fi; \
	done; \
	if [ -z "$(ONLY)" ] && [ -f tests/runtime/hdrcheck.sh ]; then \
	  printf 'RUN  hdrcheck\n'; \
	  if CC="$(CC)" sh tests/runtime/hdrcheck.sh; then printf 'PASS hdrcheck\n'; else printf 'FAIL hdrcheck\n'; rc=1; fi; \
	fi; \
	exit $$rc

ifneq ($(strip $(RT_OS_SH_TEST_SRC)),)
test-rt-os: $(RT_B)/libsc_os_posix.a
endif
test-rt-os: $(RT_OS_BINS)
	@rc=0; \
	for t in $(RT_OS_TEST_NAMES); do \
	  printf 'RUN  %s\n' "$$t"; \
	  if $(RT_SAN)/$$t; then printf 'PASS %s\n' "$$t"; else printf 'FAIL %s\n' "$$t"; rc=1; fi; \
	done; \
	for t in $(RT_OS_SH_TEST_NAMES); do \
	  printf 'RUN  %s\n' "$$t"; \
	  if B="$(abspath $(B))" CC="$(CC)" sh "tests/runtime/$$t.sh"; then printf 'PASS %s\n' "$$t"; else printf 'FAIL %s\n' "$$t"; rc=1; fi; \
	done; \
	exit $$rc

.PHONY: test-rt-core test-rt-os rt-archives

# ---- Native slice runtime (transitional monolithic libcraft.a) ----
# The native driver and tests still link build/libcraft.a from runtime/*.c.

LIBSC := $(B)/libcraft.a
RT_NATIVE_SRC := runtime/craft_bounds.c runtime/craft_platform.c \
                 runtime/craft_poll.c runtime/craft_rt.c runtime/craft_str.c \
                 $(sort $(wildcard runtime/num/*.c)) \
                 runtime/testrun/sc_testrun.c
RT_NATIVE_MATH_SRC := $(sort $(wildcard runtime/math/core/*.c) \
                              $(wildcard runtime/math/exact/*.c))
RT_NATIVE_OBJ := $(patsubst runtime/%.c,$(B)/rt-native/%.o,$(RT_NATIVE_SRC)) \
                 $(patsubst runtime/%.c,$(B)/rt-native-math/%.o,$(RT_NATIVE_MATH_SRC))
RT_NATIVE_CFLAGS := $(filter-out $(SAN),$(CFLAGS)) -Iruntime/include
RT_NATIVE_MATH_CFLAGS := $(RT_NATIVE_CFLAGS) -ffp-contract=off -fno-builtin

$(B)/rt-native/%.o: runtime/%.c
	@mkdir -p $(@D)
	$(CC) $(RT_NATIVE_CFLAGS) -c $< -o $@

$(B)/rt-native-math/%.o: runtime/%.c
	@mkdir -p $(@D)
	$(CC) $(RT_NATIVE_MATH_CFLAGS) -c $< -o $@

$(LIBSC): $(RT_NATIVE_OBJ)
	@mkdir -p $(@D)
	@rm -f $@
	$(AR) rcs $@ $^

libcraft: $(LIBSC) $(RT_B)/libsc_num.a

build: all libcraft

$(B)/unit/test_rt: tests/unit/test_rt.c tests/unit/harness.h $(LIBSC)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Iruntime $< $(LIBSC) $(LDFLAGS) -o $@

hdrcheck: hdrcheck-runtime
hdrcheck-runtime:
	@mkdir -p $(B)
	@set -e; for h in $(wildcard runtime/*.h); do \
	  printf 'check %s\n' "$$h"; \
	  printf '#include "%s"\nint sc_hdrcheck_dummy;\n' "$$(basename "$$h")" > $(B)/hdrcheck-rt.c; \
	  $(CC) $(CFLAGS) -MMD -MF $(B)/hdrcheck-rt.d -Iruntime -fsyntax-only $(B)/hdrcheck-rt.c; \
	done

.PHONY: libcraft build hdrcheck-runtime

-include $(RT_NATIVE_OBJ:.o=.d)
