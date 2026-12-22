#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "syntax/ast_priv.h"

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

static HirDef *def(Sema *s, HirUnit *u, const char *n) {
    return scope_lookup(u->scope, intern(s->in, n, strlen(n)), 0, UINT32_MAX);
}

int main(void) {
    {
        Sema *s = sema_new(NULL);

        (void)prelude_load(s);
        ct_install(s);
        {
            HirUnit *u = load(s, "const A: str = file();\nconst B: u32 = line();\n");
            const CtVal *v = NULL;

            CHECK_EQ_INT(unit_process(s, u), 0);
            CHECK_EQ_INT(ct_eval_const(s, def(s, u, "A"), &v), 0);
            CHECK(v && v->k == CV_STR && v->as.s.n > 0);
            CHECK_EQ_INT(ct_eval_const(s, def(s, u, "B"), &v), 0);
            CHECK(v && v->k == CV_INT && v->as.i >= 1);
        }
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);

        (void)prelude_load(s);
        ct_install(s);
        {
            HirUnit *u = load(s, "const C: i32 = error(\"boom\");\n");
            const CtVal *v = NULL;

            CHECK_EQ_INT(unit_process(s, u), 0);
            CHECK_EQ_INT(ct_eval_const(s, def(s, u, "C"), &v), 1);
            CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E601 from error() */
        }
        sema_free(s);
    }

    TEST_MAIN_END()
}
