#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct.h"
#include "ct/value.h"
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

static HirDef *def(Sema *s, HirUnit *u, const char *name) {
    return scope_lookup(u->scope, intern(s->in, name, strlen(name)), 0, UINT32_MAX);
}

int main(void) {
    {
        Sema *s = sema_new(NULL);
        ct_install(s);
        HirUnit *u = load(s, "const N: i32 = 2 + 2;\nconst M: i32 = N * 3;\n");
        const CtVal *v = NULL;

        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT(ct_eval_const(s, def(s, u, "N"), &v), 0);
        CHECK(v && v->k == CV_INT && v->as.i == 4);
        CHECK_EQ_INT(ct_eval_const(s, def(s, u, "M"), &v), 0);
        CHECK(v && v->as.i == 12);
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        ct_install(s);
        HirUnit *u = load(s, "const N: i32 = 4294967295 as u8 as i32;\n");
        const CtVal *v = NULL;

        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT(ct_eval_const(s, def(s, u, "N"), &v), 0);
        CHECK(v && v->as.i == 255);                 /* wraps at u8 */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        ct_install(s);
        HirUnit *u = load(s, "const A: i32 = B;\nconst B: i32 = A;\n");
        const CtVal *v = NULL;

        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT(ct_eval_const(s, def(s, u, "A"), &v), 1);
        CHECK(diags_count(s->diags, SEV_ERROR) >= 1);   /* E606 */
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "const N: i32 = 7 / 0;\n");
        const CtVal *v = NULL;

        ct_install(s);
        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT(ct_eval_const(s, def(s, u, "N"), &v), 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E601 division by zero */
        sema_free(s);
    }

    TEST_MAIN_END()
}
