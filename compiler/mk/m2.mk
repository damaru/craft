# M2 helpers: the cinclude tool (created by M2f).

ifneq ($(wildcard tools/cinctool.c),)
ALL_TARGETS += $(B)/tools/cinctool

$(B)/tools/cinctool: tools/cinctool.c $(LIBCOMP) $(LIBBASE)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(LIBCOMP) $(LIBBASE) $(LDFLAGS) -o $@
endif
