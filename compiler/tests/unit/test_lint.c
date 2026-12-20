#include "harness.h"
#include "lint.h"

int main(void) {
    LintId id;
    LintLevel lv;

    CHECK_EQ_STR(lint_name(LINT_IMPLICIT_DROP), "implicit_drop");
    CHECK_EQ_STR(lint_name(LINT_UNREACHABLE_CODE), "unreachable_code");
    CHECK_EQ_STR(lint_name(LINT_UNUSED_SCOPE_RESULT), "unused_scope_result");
    CHECK_EQ_STR(lint_name(LINT_UNWAITED_CHILD), "unwaited_child");
    CHECK_EQ_STR(lint_name(LINT_SINGLE_THREAD_DEADLOCK), "single_thread_deadlock");
    CHECK_EQ_STR(lint_name(LINT_BLOCKING_IN_TIMED_SCOPE), "blocking_in_timed_scope");
    CHECK_EQ_INT(LINT_COUNT, 6);

    CHECK_EQ_INT(lint_default(LINT_IMPLICIT_DROP), LINT_NOTE);
    CHECK_EQ_INT(lint_default(LINT_UNREACHABLE_CODE), LINT_WARN);
    CHECK_EQ_INT(lint_default(LINT_UNUSED_SCOPE_RESULT), LINT_WARN);
    CHECK_EQ_INT(lint_default(LINT_UNWAITED_CHILD), LINT_WARN);
    CHECK_EQ_INT(lint_default(LINT_SINGLE_THREAD_DEADLOCK), LINT_WARN);
    CHECK_EQ_INT(lint_default(LINT_BLOCKING_IN_TIMED_SCOPE), LINT_WARN);

    CHECK_EQ_STR(lint_level_name(LINT_ALLOW), "allow");
    CHECK_EQ_STR(lint_level_name(LINT_NOTE), "note");
    CHECK_EQ_STR(lint_level_name(LINT_WARN), "warn");
    CHECK_EQ_STR(lint_level_name(LINT_DENY), "deny");

    CHECK(lint_find("implicit_drop", &id));
    CHECK_EQ_INT(id, LINT_IMPLICIT_DROP);
    CHECK(lint_find("unreachable_code", &id));
    CHECK_EQ_INT(id, LINT_UNREACHABLE_CODE);
    CHECK(!lint_find("nope", &id));

    CHECK(lint_parse("implicit_drop=deny", &id, &lv));
    CHECK_EQ_INT(id, LINT_IMPLICIT_DROP);
    CHECK_EQ_INT(lv, LINT_DENY);

    CHECK(lint_parse("unwaited_child=allow", &id, &lv));
    CHECK_EQ_INT(lv, LINT_ALLOW);

    CHECK(!lint_parse("nope=warn", &id, &lv));
    CHECK(!lint_parse("implicit_drop=nope", &id, &lv));
    CHECK(!lint_parse("implicit_drop", &id, &lv));
    CHECK(!lint_parse("=warn", &id, &lv));
    CHECK(!lint_parse("implicit_drop=", &id, &lv));

    TEST_MAIN_END()
}
