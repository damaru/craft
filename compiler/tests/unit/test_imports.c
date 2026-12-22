#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/fsutil.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_file(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");

    CHECK(f != NULL);
    fputs(text, f);
    fclose(f);
}

static Sema *run(const char *main_path, int *rc_out) {
    Sema *s = sema_new(NULL);
    HirUnit *u = sema_load_main(s, main_path);

    *rc_out = u ? unit_process(s, u) : 2;
    return s;
}

int main(void) {
    char dir[] = "/tmp/craft-imp-XXXXXX";
    char *a, *mainp, *cy1, *cy2, *bad;
    int rc = 0;
    Sema *s;

    CHECK(mkdtemp(dir) != NULL);
    a = fs_join(dir, "a.craft");
    mainp = fs_join(dir, "main.craft");
    cy1 = fs_join(dir, "cy1.craft");
    cy2 = fs_join(dir, "cy2.craft");
    bad = fs_join(dir, "bad.craft");

    write_file(a, "pub const A: i32 = 1;\nconst B: i32 = 2;\n");

    write_file(mainp, "use a = include(\"a.craft\");\nfn f() -> i32 { return a.A; }\n");
    s = run(mainp, &rc);
    CHECK_EQ_INT(rc, 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    sema_free(s);

    write_file(mainp, "use a = include(\"a.craft\");\nfn f() -> i32 { return a.B; }\n");
    s = run(mainp, &rc);
    CHECK_EQ_INT(rc, 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E204 */
    sema_free(s);

    write_file(mainp, "include(\"nope.craft\");\n");
    s = run(mainp, &rc);
    CHECK_EQ_INT(rc, 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E200 */
    sema_free(s);

    write_file(cy1, "include(\"cy2.craft\");\n");
    write_file(cy2, "include(\"cy1.craft\");\n");
    s = run(cy1, &rc);
    CHECK_EQ_INT(rc, 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E202 */
    sema_free(s);

    {
        char *b2 = fs_join(dir, "b2.craft");

        write_file(a, "pub const A: i32 = 1;\n");
        write_file(b2, "pub const A: i32 = 2;\n");
        write_file(mainp, "include(\"a.craft\");\ninclude(\"b2.craft\");\nfn f() -> i32 { return A; }\n");
        s = run(mainp, &rc);
        CHECK_EQ_INT(rc, 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E203 ambiguous */
        sema_free(s);

        write_file(mainp, "include(\"a.craft\");\nfn f() -> i32 { return A; }\n");
        s = run(mainp, &rc);
        CHECK_EQ_INT(rc, 0);                                     /* unqualified import works */
        sema_free(s);
        free(b2);
    }

    {
        write_file(mainp, "test \"t\" { }\ntest \"t\" { }\n");
        s = run(mainp, &rc);
        CHECK_EQ_INT(rc, 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E211 duplicate test */
        sema_free(s);
    }

    write_file(bad, "fn f() -> i32 { return missing; }\n");
    write_file(mainp, "include(\"bad.craft\");\n");
    s = run(mainp, &rc);
    CHECK_EQ_INT(rc, 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* error in the import propagates */
    sema_free(s);

    free(a); free(mainp); free(cy1); free(cy2); free(bad);
    TEST_MAIN_END()
}
