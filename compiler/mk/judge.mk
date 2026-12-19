# mk/judge.mk — build rule for the standalone C99 proof checker `judge`.
#
# Per spec/rules.md §D.3, judge/ shares ZERO headers or source files with
# compiler/src/ and compiles strictly as -std=c99 with no -I of src/.
# Note: per mk/README, this fragment must not modify CFLAGS.

JUDGE_SRCS := $(wildcard judge/*.c)
JUDGE_OBJS := $(patsubst judge/%.c,$(B)/obj/judge/%.o,$(JUDGE_SRCS))
JUDGE_CFLAGS := -std=c99 -Wall -Wextra -Wpedantic -Werror -g -O0 -Ijudge

$(B)/obj/judge/%.o: judge/%.c
	@mkdir -p $(dir $@)
	$(CC) $(JUDGE_CFLAGS) -c $< -o $@

$(B)/judge: $(JUDGE_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(JUDGE_CFLAGS) $(JUDGE_OBJS) -o $@

.PHONY: judge
judge: $(B)/judge

ifneq ($(JUDGE_SRCS),)
ALL_TARGETS += $(B)/judge
endif
