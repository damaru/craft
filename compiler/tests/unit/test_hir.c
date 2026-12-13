#include "harness.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/scope.h"
#include "sema/modules.h"
#include "sema/resolve.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/tcfg.h"
#include "sema/fsutil.h"
#include "sema/ast_view.h"
#include "sema/diag_codes.h"
#include "ct/value.h"
#include "ct/ct.h"
#include "ct/hyg.h"
#include "driver/cmd_sema.h"

#include <string.h>

static void sema_bare(Sema *s) {
    memset(s, 0, sizeof *s);
    s->arena = arena_new();
    s->in = intern_new();
    s->map = srcmap_new();
    s->diags = diags_new(s->map);
    s->ast = ast_new(s->arena, s->in, s->map, s->diags);
}

int main(void) {
    Sema s;
    Pos p = { 0, 0 };
    HirDef *fn, *al, *head;
    HirTy *ty, *arg, *alias_ty;
    HirExpr *e;

    sema_bare(&s);
    fn = hdef_new(&s, DK_FN, intern(s.in, "f", 1), p, NULL);
    CHECK_EQ_INT(fn->kind, DK_FN);
    CHECK_EQ_INT(fn->state, DS_DECLARED);
    CHECK_EQ_INT(fn->flags, 0);

    e = hexpr_new(&s, HX_INT, p);
    CHECK_EQ_INT(e->kind, HX_INT);

    arg = hty_new(&s, HT_NAME, p);
    arg->def = hdef_new(&s, DK_PRIM, intern(s.in, "i32", 3), p, NULL);
    ty = hty_new(&s, HT_NAME, p);
    ty->def = hdef_new(&s, DK_STRUCT, intern(s.in, "Vec", 3), p, NULL);
    ty->args.v = arena_alloc(s.arena, sizeof *ty->args.v);
    ty->args.v[0] = arg;
    ty->args.n = 1;
    {
        char buf[64];

        CHECK_EQ_STR(hty_str(&s, ty, buf, sizeof buf), "Vec(i32)");
        CHECK_EQ_STR(hty_str(&s, arg, buf, sizeof buf), "i32");
    }

    {
        HirTy *arr = hty_new(&s, HT_ARRAY, p);
        char buf[64];

        arr->inner = arg;
        CHECK_EQ_STR(hty_str(&s, arr, buf, sizeof buf), "[<len>]i32");
    }
    {
        HirTy *res = hty_new(&s, HT_RESULT, p);
        HirTy *err = hty_new(&s, HT_NAME, p);
        char buf[64];

        err->def = hdef_new(&s, DK_PRIM, intern(s.in, "bool", 4), p, NULL);
        res->inner = arg;
        res->inner2 = err;
        CHECK_EQ_STR(hty_str(&s, res, buf, sizeof buf), "i32 or bool");
    }

    al = hdef_new(&s, DK_ALIAS, intern(s.in, "A", 1), p, NULL);
    head = hdef_new(&s, DK_STRUCT, intern(s.in, "S", 1), p, NULL);
    alias_ty = hty_new(&s, HT_NAME, p);
    alias_ty->def = head;
    al->as.alias.target = alias_ty;
    al->as.alias.head = head;
    {
        HirTy *thru = hty_new(&s, HT_NAME, p);

        thru->def = al;
        CHECK(hty_head(thru) == head);
        CHECK(hty_head(ty) == ty->def);
        CHECK(hty_head(NULL) == NULL);
    }

    /* SH-H3: an alias chain that loops has no head.  hty_head follows
       DK_ALIAS targets in a while loop, so before the bound it never returned
       for this graph; the elaborator now refuses to build one from source, and
       this is the second line of defence for any other construction path. */
    {
        HirDef *ma = hdef_new(&s, DK_ALIAS, intern(s.in, "M", 1), p, NULL);
        HirDef *na = hdef_new(&s, DK_ALIAS, intern(s.in, "N", 1), p, NULL);
        HirTy *to_n = hty_new(&s, HT_NAME, p);
        HirTy *to_m = hty_new(&s, HT_NAME, p);

        to_n->def = na;
        to_m->def = ma;
        ma->as.alias.target = to_n;
        na->as.alias.target = to_m;
        ma->as.alias.head = NULL;
        na->as.alias.head = NULL;
        CHECK(hty_head(to_n) != NULL);      /* bounded: returns a link */
        CHECK(hty_head(to_m) != NULL);
    }

    {
        HirArm *arm = hir_arm_new(&s, NULL, NULL, e, NULL, p);
        HirCapture *cap = hir_capture_new(&s, fn, HCAP_REF, p);

        CHECK(arm->body == e);
        CHECK_EQ_INT(cap->mode, HCAP_REF);
        CHECK_EQ_STR(hir_field_name(&s, intern(s.in, "x", 1)), "x");
    }

    /* -Wswitch over the kind field with a value above HK_M3_BASE must compile clean */
    switch (e->kind) {
    case HX_INT: break;
    case HK_M3_BASE + 1: break;
    default: break;
    }

    ast_free(s.ast);
    diags_free(s.diags);
    srcmap_free(s.map);
    intern_free(s.in);
    arena_free(s.arena);
    TEST_MAIN_END()
}
