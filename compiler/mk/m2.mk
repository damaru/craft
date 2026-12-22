# M2 helpers: the cinclude tool (created by M2f).

ifneq ($(wildcard tools/cinctool.c),)
ALL_TARGETS += $(B)/tools/cinctool

$(B)/tools/cinctool: tools/cinctool.c $(LIBCOMP) $(LIBBASE)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(LIBCOMP) $(LIBBASE) $(LDFLAGS) -o $@

# ISS-215: cinctool --names= with a long list, run against this build
# configuration's binary so the debug configuration checks it under ASan/UBSan.
TEST_TARGETS += test-cinctool

test-cinctool: $(B)/tools/cinctool
	@sh tests/tools/cinctool.sh "$(abspath $(B)/tools/cinctool)"

# The script-mode cinclude cases drive $(B)/tools/cinctool.  It is built with
# `all`; naming it here keeps `make test` alone from running those cases with
# no tool for them to drive (the same reason syntax.mk names craftparse).
test-conf: $(B)/tools/cinctool

.PHONY: test-cinctool
endif
