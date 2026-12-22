#include "harness.h"

#include "base/diag.h"
#include "ct/hyg.h"
#include "ct/hyg_stamp.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "syntax/ast_priv.h"

#include <stdlib.h>
#include <string.h>

static void sema_bare(Sema *s) {
    memset(s, 0, sizeof *s);
    s->arena = arena_new();
    s->in = intern_new();
    s->map = srcmap_new();
    s->diags = diags_new(s->map);
    s->ast = ast_new(s->arena, s->in, s->map, s->diags);
}

static HirDef *mkdef(Sema *s, DefKind k, const char *name, Pos pos, HirUnit *u) {
    return hdef_new(s, k, intern(s->in, name, strlen(name)), pos, u);
}

static void cleanup(Sema *s) {
    free(s->hyg);
    ast_free(s->ast);
    diags_free(s->diags);
    srcmap_free(s->map);
    intern_free(s->in);
    arena_free(s->arena);
}

int main(void) {
    Sema s;
    FileId f;
    Pos qroot, call1, call2;
    Span qspan, cspan1, cspan2;
    OriginId o1, o2;
    HygId h1, h2;
    HirScope *unit_scope, *caller, *exp, *exp2;
    HirDef *macro, *priv, *hid, *cx, *bx, *it, *sp;
    const Node *tmpl, *tmpl2, *b1, *b2, *b3, *ref, *bad, *idn;
    Sym sx, sitem = 0, shelper = 0;

    sema_bare(&s);

    f = srcmap_add(s.map, "q.craft",
                   "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", 62);
    qspan = (Span){ f, 4, 20 };
    cspan1 = (Span){ f, 30, 36 };
    cspan2 = (Span){ f, 40, 46 };
    qroot = (Pos){ f, 4 };
    call1 = (Pos){ f, 30 };
    call2 = (Pos){ f, 40 };

    unit_scope = scope_new(&s, NULL, 1);
    macro = mkdef(&s, DK_CTFN, "m", qroot, NULL);
    sx = intern(s.in, "x", 1);
    o1 = ast_origin_new(s.ast, qspan, cspan1, 0, macro->name);
    h1 = hyg_new(&s, o1, macro, unit_scope, qroot);
    o2 = ast_origin_new(s.ast, qspan, cspan2, 0, macro->name);
    h2 = hyg_new(&s, o2, macro, unit_scope, qroot);
    CHECK_EQ_INT(h1, 1);
    CHECK_EQ_INT(h2, 2);
    CHECK(h1 != h2);
    CHECK(hyg_get(&s, h1) != NULL && hyg_get(&s, h2) != NULL);

    /* (a), (c): one template, two expansions; keys differ across expansions and
     * are stable within one. */
    {
        Node *t = ast_alloc(s.ast, NK_IDENT, (Span){ f, 6, 7 });

        t->name = intern(s.in, "x", 1);
        tmpl = t;
    }
    b1 = ast_splice_clone(s.ast, tmpl, o1);
    b2 = ast_splice_clone(s.ast, tmpl, o2);
    b3 = ast_splice_clone(s.ast, tmpl, o1);
    CHECK_EQ_INT(hyg_key(&s, tmpl), 0);
    CHECK_EQ_INT(hyg_key(&s, b1), h1);
    CHECK_EQ_INT(hyg_key(&s, b2), h2);
    CHECK_EQ_INT(hyg_key(&s, b3), h1);

    /* (b): a quote binder keeps its key and never captures a call-site name;
     * a call-site reference still sees the call-site binding. */
    caller = scope_new(&s, NULL, 3);
    cx = mkdef(&s, DK_LOCAL, "x", call1, NULL);
    CHECK(hyg_declare(&s, caller, cx, NULL, false) == NULL);
    exp = scope_new(&s, caller, 3);
    bx = mkdef(&s, DK_LOCAL, "x", qroot, NULL);
    CHECK(hyg_declare(&s, exp, bx, b1, false) == NULL);
    CHECK_EQ_INT(bx->hyg, h1);
    CHECK(hyg_lookup_binder(exp, sx, h1, UINT32_MAX) == bx);
    CHECK(hyg_lookup_binder(exp, sx, 0, UINT32_MAX) == cx);
    exp2 = scope_new(&s, caller, 3);
    CHECK(hyg_lookup_binder(exp2, sx, h1, UINT32_MAX) == NULL);

    /* Hygienic item names: quote-written names are flagged, spliced ones bind
     * in the caller. */
    {
        Node *t = ast_alloc(s.ast, NK_IDENT, (Span){ f, 8, 12 });

        t->name = intern(s.in, "item", 4);
        tmpl2 = t;
        sitem = t->name;
    }
    ref = ast_splice_clone(s.ast, tmpl2, o1);
    it = mkdef(&s, DK_FN, "item", qroot, NULL);
    CHECK(hyg_declare(&s, unit_scope, it, ref, true) == NULL);
    CHECK((it->flags & DF_HYGIENIC) != 0);
    CHECK_EQ_INT(it->hyg, h1);
    {
        Node *src = ast_alloc(s.ast, NK_IDENT, (Span){ f, 50, 54 });

        src->name = sitem;
        sp = mkdef(&s, DK_FN, "item", (Pos){ f, 50 }, NULL);
        CHECK(hyg_declare(&s, unit_scope, sp, src, true) == NULL);
        CHECK((sp->flags & DF_HYGIENIC) == 0);
        CHECK_EQ_INT(sp->hyg, 0);
    }

    /* R2-2: free names in a quote resolve in the defining unit, private items
     * included; names only the expansion can see are not free names. */
    priv = mkdef(&s, DK_FN, "helper", qroot, NULL);
    scope_declare(unit_scope, priv);
    CHECK((priv->flags & DF_PUB) == 0);
    shelper = priv->name;
    CHECK(hyg_lookup_defsite(&s, h1, shelper, UINT32_MAX) == priv);

    hid = mkdef(&s, DK_FN, "hidden", qroot, NULL);
    hid->hyg = h1;
    scope_declare(unit_scope, hid);
    CHECK(hyg_lookup_defsite(&s, h2, hid->name, UINT32_MAX) == NULL);

    {
        Node *t = ast_alloc(s.ast, NK_IDENT, (Span){ f, 9, 15 });

        t->name = shelper;
        ref = ast_splice_clone(s.ast, t, o1);
    }
    CHECK(hyg_resolve_ref(&s, exp2, ref, UINT32_MAX) == priv);

    bad = ast_alloc(s.ast, NK_IDENT, (Span){ f, 10, 14 });
    ((Node *)bad)->name = intern(s.in, "nope", 4);
    ((Node *)bad)->org = o1;
    CHECK(hyg_resolve_ref(&s, exp2, bad, UINT32_MAX) == NULL);
    CHECK_EQ_INT(diags_count(s.diags, SEV_ERROR), 1);

    /* meta.ident: a source-less identifier at the call site, stamp 0. */
    CHECK(hyg_ident_ok("Point_eq", 8));
    CHECK(hyg_ident_ok("where", 5));
    CHECK(!hyg_ident_ok("", 0));
    CHECK(!hyg_ident_ok("1x", 2));
    CHECK(!hyg_ident_ok("a-b", 3));
    CHECK(!hyg_ident_ok("fn", 2));
    idn = hyg_ident_node(&s, intern(s.in, "Point_eq", 8), call2);
    CHECK_EQ_INT(idn->kind, NK_IDENT);
    CHECK_EQ_INT(idn->org, 0);
    CHECK_EQ_INT(hyg_key(&s, idn), 0);
    CHECK_EQ_INT(node_pos(idn).file, f);
    CHECK_EQ_INT(node_pos(idn).off, call2.off);
    CHECK_EQ_STR(node_text(s.ast, idn->name), "Point_eq");
    {
        HirDef *pe = mkdef(&s, DK_LOCAL, "Point_eq", call2, NULL);

        CHECK(hyg_declare(&s, caller, pe, NULL, false) == NULL);
        CHECK(hyg_resolve_ref(&s, caller, idn, UINT32_MAX) == pe);
    }

    cleanup(&s);
    TEST_MAIN_END()
}
