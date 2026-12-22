#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/modules.h"
#include "sema/sema.h"
#include "sema/fsutil.h"
#include "sema/scope.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char dir[] = "/tmp/craft-mod-XXXXXX";
    char *inc;
    char *path;
    SemaOpts o;
    Sema *s;
    ModFind f;
    FileId mainf;
    Module *m;
    Pos at = { 0, 0 };

    CHECK(mkdtemp(dir) != NULL);
    inc = fs_join(dir, "inc");
    CHECK(fs_mkdirs(inc) == 0);
    path = fs_join(inc, "a.craft");
    {
        FILE *fp = fopen(path, "wb");

        CHECK(fp != NULL);
        fputs("const A: i32 = 1;\n", fp);
        fclose(fp);
    }

    memset(&o, 0, sizeof o);
    o.incdirs = (const char **)&inc;
    o.nincdirs = 1;
    s = sema_new(&o);
    mainf = srcmap_add(s->map, "/tmp/main.craft", "include(\"a.craft\");\n",
                       strlen("include(\"a.craft\");\n"));

    /* bare form skips the including file's directory and searches -I */
    CHECK_EQ_INT(modules_find(s, mainf, "a.craft", 0, false, at, &f), 0);
    CHECK(strcmp(f.root, "include") == 0);
    m = modules_load(s, &f, at);
    CHECK(m != NULL);
    CHECK(modules_load(s, &f, at) == m);          /* include-once by real path */
    CHECK(unit_is_compiler_provided(NULL) == false);

    /* repeated import in one unit is a no-op */
    {
        HirUnit *u = arena_alloc(s->arena, sizeof *u);

        memset(u, 0, sizeof *u);
        u->scope = scope_new(s, NULL, 1);
        CHECK_EQ_INT(modules_import(s, u, m, 0, false, at), 0);
        CHECK_EQ_INT(modules_import(s, u, m, 0, false, at), 0);
        CHECK_EQ_INT((int)u->nimports, 1);
        CHECK(unit_imports(u, m->unit));
    }

    /* a missing module reports E200 with the directories tried */
    CHECK_EQ_INT(modules_find(s, mainf, "nope.craft", 0, false, at, &f), -1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);

    free(inc);
    free(path);
    sema_free(s);
    TEST_MAIN_END()
}
