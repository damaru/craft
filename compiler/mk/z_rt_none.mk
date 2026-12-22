# M8 `none` OS stubs archive (libsc_os_none.a) generated from runtime/include/craft_os.h.

GENSTUB_BIN := $(B)/tools/genstub
GENSTUB_DIR := $(B)/gen/none

$(GENSTUB_BIN): runtime/tools/genstub.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -Wall -Wextra -pedantic -Werror -O2 $< -o $@

$(RT_B)/libsc_os_none.a: $(GENSTUB_BIN) runtime/include/craft_os.h
	@mkdir -p $(GENSTUB_DIR) $(RT_B)/obj/os_none $(@D)
	@$(GENSTUB_BIN) runtime/include/craft_os.h $(GENSTUB_DIR)
	@for f in $(GENSTUB_DIR)/*.c; do \
	  stem=$$(basename "$$f" .c); \
	  $(CC) $(RTFLAGS) -Wno-unused-parameter -Iruntime/include -Iruntime/os/stdc -c "$$f" -o "$(RT_B)/obj/os_none/$$stem.o" || exit 1; \
	done
	@rm -f $@
	@$(AR) rcs $@ $(RT_B)/obj/os_none/*.o

ALL_TARGETS += $(RT_B)/libsc_os_none.a
