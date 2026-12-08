CC ?= cc
B ?= build
OPT ?= -O0
SAN ?= -fsanitize=address,undefined -fno-sanitize-recover=all

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -g $(OPT) $(SAN) -Isrc -Isrc/base -MMD -MP
LDFLAGS = $(SAN)

LIBBASE = $(B)/libbase.a
LIBCOMP = $(B)/libcomp.a

TEST_TARGETS =
ALL_TARGETS =

SRC_ALL  := $(wildcard src/*/*.c)
SRC_BASE := $(wildcard src/base/*.c)
SRC_COMP := $(filter-out src/driver/main.c,$(filter-out $(SRC_BASE),$(SRC_ALL)))

BASE_OBJ := $(patsubst src/%.c,$(B)/obj/%.o,$(SRC_BASE))
COMP_OBJ := $(patsubst src/%.c,$(B)/obj/%.o,$(SRC_COMP))

# ar keys members by basename, and basenames may repeat across directories,
# so each object is staged under a <dir>__<name>.o member name.
member = $(B)/ar/$(notdir $(patsubst %/,%,$(dir $(1))))__$(basename $(notdir $(1))).o
BASE_MEM := $(foreach o,$(BASE_OBJ),$(call member,$(o)))
COMP_MEM := $(foreach o,$(COMP_OBJ),$(call member,$(o)))

all: $(ALL_TARGETS) $(LIBBASE) $(LIBCOMP)

$(B)/obj/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

define MEMBER_RULE
$(call member,$(1)): $(1)
	@mkdir -p $$(@D)
	cp $$< $$@
endef

$(foreach o,$(BASE_OBJ) $(COMP_OBJ),$(eval $(call MEMBER_RULE,$(o))))

$(LIBBASE): $(BASE_MEM)
	@mkdir -p $(@D)
	@rm -f $@
	ar rcs $@ $^

$(LIBCOMP): $(COMP_MEM)
	@mkdir -p $(@D)
	@rm -f $@
	ar rcs $@ $^

clean:
	rm -rf $(B)

.PHONY: all clean

-include $(BASE_OBJ:.o=.d) $(COMP_OBJ:.o=.d)
-include mk/*.mk