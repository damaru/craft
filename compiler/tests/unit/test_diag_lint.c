#define _POSIX_C_SOURCE 200809L
#include "diag.h"
#include "harness.h"
#include "lint.h"
#include "srcmap.h"
#include <stdlib.h>
#include <string.h>

static char *render(Diags *d, bool json) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, json);
    fclose(f);
    return buf;
}

int main(void) {
    SrcMap *m = srcmap_new();
    FileId fa = srcmap_add(m, "a.craft", "ab\ncd\n", 6);
    Diags *d;
    DiagId id;
    char *s;

    d = diags_new(m);
    CHECK_EQ_INT(diags_lint_level(d, LINT_IMPLICIT_DROP), LINT_NOTE);
    CHECK_EQ_INT(diags_lint_level(d, LINT_UNWAITED_CHILD), LINT_WARN);

    id = diag_lint(d, LINT_IMPLICIT_DROP, (Pos){fa, 0}, "drop inserted %s", "here");
    CHECK(id != DIAG_NONE);
    CHECK_EQ_INT(diags_count(d, SEV_NOTE), 1);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);

    diags_set_lint(d, LINT_UNWAITED_CHILD, LINT_DENY);
    id = diag_lint(d, LINT_UNWAITED_CHILD, (Pos){fa, 3}, "child not waited");
    CHECK(id != DIAG_NONE);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);

    diags_set_lint(d, LINT_UNUSED_SCOPE_RESULT, LINT_ALLOW);
    CHECK_EQ_INT(diag_lint(d, LINT_UNUSED_SCOPE_RESULT, (Pos){fa, 0}, "x"), DIAG_NONE);

    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: note: [implicit_drop]: drop inserted here\n"
                    "a.craft:2:1: error: [unwaited_child]: child not waited\n");
    free(s);
    s = render(d, true);
    CHECK_EQ_STR(s, "{\"code\":null,\"lint\":\"implicit_drop\",\"severity\":\"note\","
                    "\"message\":\"drop inserted here\",\"span\":{\"file\":\"a.craft\",\"line\":1,\"col\":1},"
                    "\"notes\":[],\"fix\":null}\n"
                    "{\"code\":null,\"lint\":\"unwaited_child\",\"severity\":\"error\","
                    "\"message\":\"child not waited\",\"span\":{\"file\":\"a.craft\",\"line\":2,\"col\":1},"
                    "\"notes\":[],\"fix\":null}\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_lint(d, LINT_IMPLICIT_DROP, (Pos){fa, 0}, "before");
    diags_set_lint(d, LINT_IMPLICIT_DROP, LINT_DENY);
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: note: [implicit_drop]: before\n");
    free(s);
    diag_lint(d, LINT_IMPLICIT_DROP, (Pos){fa, 3}, "after");
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
    CHECK_EQ_INT(diags_count(d, SEV_NOTE), 1);
    diags_free(d);

    srcmap_free(m);
    TEST_MAIN_END()
}
