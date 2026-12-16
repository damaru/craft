#include "harness.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <string.h>

/* Every builtin name of spec/language.md §13.1 must be a prelude name. */
static const char *const builtins[] = {
    "box", "box_zeroed", "try_box", "try_box_zeroed", "free",
    "raw_ptr", "drop", "swap", "replace", "take", "unbox",
    "volatile_read", "volatile_write", "trap", "unreachable",
    "sleep", "checkpoint", "get_unchecked", "get_unchecked_mut", NULL
};

static const char *const types[] = {
    "Option", "Result", "Cancelled", "Task", NULL
};

static const char *const reqs[] = {
    "Copy", "Zeroable", "Plain", "Eq", "PartialEq", "Ord", "PartialOrd",
    "Iterator", "IntoIter", "Hash", "Send", "Sync", "Drop",
    "Deref", "DerefMut", "Index", "IndexMut", "AsSlice",
    "ErrFrom", "Integer", NULL
};

int main(void) {
    Sema *s = sema_new(NULL);
    int loaded = prelude_load(s);

    if (loaded == 0) {
        /* run outside the source tree: nothing to compare against */
        sema_free(s);
        TEST_MAIN_END()
    }
    for (uint32_t i = 0; builtins[i]; i++) {
        Sym n = intern(s->in, builtins[i], strlen(builtins[i]));

        CHECK(scope_member(prelude_scope(s), n) != NULL);
        CHECK(prelude_reserved(s, n) == RS_NONE);
    }
    for (uint32_t i = 0; types[i]; i++)
        CHECK(scope_member(prelude_scope(s), intern(s->in, types[i], strlen(types[i]))) != NULL);
    for (uint32_t i = 0; reqs[i]; i++)
        CHECK(scope_member(prelude_scope(s), intern(s->in, reqs[i], strlen(reqs[i]))) != NULL);

    /* reserved words are not prelude names */
    CHECK(prelude_reserved(s, intern(s->in, "f16", 3)) == RS_ALWAYS);
    CHECK(scope_member(prelude_scope(s), intern(s->in, "f16", 3)) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
