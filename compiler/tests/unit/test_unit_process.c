#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "syntax/ast_priv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HirUnit *load(Sema *s, const char *src) {
    FileId f = srcmap_add(s->map, "u.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

int main(void) {
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "fn g() -> i32 { return 1; }\nfn f() -> i32 { return g(); }\n");

        CHECK_EQ_INT(unit_process(s, u), 0);            /* forward use resolves */
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "struct S { x: i32 }\nfn f() -> i32 { return missing; }\n");

        CHECK_EQ_INT(unit_process(s, u), 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E200 */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "const A: i32 = 1;\nconst A: i32 = 2;\n");

        CHECK_EQ_INT(unit_process(s, u), 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E201 */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "fn f(a: i32) -> i32 { const b: i32 = a; return b; }\n");

        CHECK_EQ_INT(unit_process(s, u), 0);
        sema_free(s);
    }

    TEST_MAIN_END()
}
