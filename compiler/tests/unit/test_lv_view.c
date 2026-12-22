#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <string.h>

#include "lower/view.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/typeck.h"
#include "syntax/ast.h"
#include "syntax/parser.h"

/* n02: the lv_* view over typed HIR.  Build a real typed unit through
   resolve + typeck and read it back only through lv_*, checking that every
   construct the slice's emitter needs is reachable with a checked type. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "struct P { x: i32, y: i32 }\n"
        "fn add(a: i32, b: i32) -> i32 { return a + b; }\n"
        "fn f(n: i32) -> i32 {\n"
        "    var s: i32 = n;\n"
        "    s = add(s, 2);\n"
        "    if s > 0 { s = s - 1; } else { s = 0; }\n"
        "    while s < 10 { s = s + 1; }\n"
        "    const p: P = P { x: s, y: 1 };\n"
        "    const m: i32 = match s { 0 => 1, _ => p.x };\n"
        "    const a: [4]i32 = [1, 2, 3, 4];\n"
        "    const t: (i32, i32) = (s, a[0]);\n"
        "    const q: f64 = 1.5;\n"
        "    const w: str = \"hi\";\n"
        "    return m + t.0;\n"
        "}\n";
    FileId f = srcmap_add(s->map, "lv.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

typedef struct Seen {
    const TyCtx *tc;
    int nerr;                     /* reachable expressions that lost their type */
    int nlocal, nint, nfloat, nstr, ncall, nstructlit, narr, ntuple, nmatch;
    int nb_add, nb_sub, nb_lt, nb_gt, nfieldtuple;
    int nlet, nassign, nreturn, nif, nwhile;
    int npat_bind;
} Seen;

static void walk_expr(const HirExpr *e, Seen *s);

static void walk_block(const HirBlock *b, Seen *s) {
    const HirStmt *const *v;
    uint32_t n;

    if (!b)
        return;
    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirStmt *st = v[i];

        switch (lv_stmt_kind(st)) {
        case HS_LET: {
            const HirPat *pat = lv_stmt_pat(st);
            const HirDef *d = lv_pat_def(pat);

            s->nlet++;
            if (d && !lv_def_text(s->tc, d)[0])
                s->nerr++;
            if (pat) {
                if (lv_pat_kind(pat) != HP_BIND)
                    s->nerr++;
                else
                    s->npat_bind++;
                if (!lv_pat_def(pat))
                    s->nerr++;
            }
            walk_expr(lv_stmt_init(st), s);
            break;
        }
        case HS_ASSIGN:
            s->nassign++;
            walk_expr(lv_stmt_cond(st), s);
            walk_expr(lv_stmt_init(st), s);
            break;
        case HS_RETURN:
            s->nreturn++;
            walk_expr(lv_stmt_cond(st), s);
            break;
        case HS_IF:
            s->nif++;
            walk_expr(lv_stmt_cond(st), s);
            walk_block(lv_stmt_then(st), s);
            walk_block(lv_stmt_els(st), s);
            break;
        case HS_WHILE:
            s->nwhile++;
            walk_expr(lv_stmt_cond(st), s);
            walk_block(lv_stmt_then(st), s);
            break;
        case HS_MATCH:
            walk_expr(lv_stmt_cond(st), s);
            break;
        default:
            walk_expr(lv_stmt_cond(st), s);
            walk_block(lv_stmt_then(st), s);
            walk_block(lv_stmt_els(st), s);
            break;
        }
    }
    walk_expr(lv_block_tail(b), s);
}

static void walk_expr(const HirExpr *e, Seen *s) {
    const HirExpr *const *v;
    uint32_t k, n;

    if (!e)
        return;
    if (lv_ty_kind(lv_expr_type(e)) == TY_ERR)
        s->nerr++;
    k = lv_expr_kind(e);
    switch (k) {
    case HX_LOCAL:
        s->nlocal++;
        if (!lv_expr_def(e))
            s->nerr++;
        break;
    case HX_INT:
        s->nint++;
        if (!lv_expr_int_signed(e))
            s->nerr++;
        break;
    case HX_FLOAT:
        s->nfloat++;
        if (!lv_expr_float(e))
            s->nerr++;
        break;
    case HX_STR: {
        size_t sn = 0;
        const uint8_t *p = lv_expr_str(e, &sn);

        s->nstr++;
        if (!p || sn != 2 || p[0] != 'h' || p[1] != 'i')
            s->nerr++;
        break;
    }
    case HX_CALL:
        s->ncall++;
        if (!lv_expr_a(e))
            s->nerr++;
        break;
    case HX_STRUCTLIT: {
        const Sym *fn;
        uint32_t nf = 0;

        s->nstructlit++;
        if (lv_ty_kind(lv_expr_type(e)) != TY_ADT || !lv_ty_adt_decl(lv_expr_type(e)))
            s->nerr++;
        lv_expr_list(e, &n);
        if (n != 2)
            s->nerr++;
        fn = lv_expr_fnames(e, &nf);
        if (!fn || nf != 2 || !fn[0] || !fn[1])
            s->nerr++;
        break;
    }
    case HX_ARRAY: {
        const Type *t = lv_expr_type(e);
        uint64_t len = 0;

        s->narr++;
        lv_expr_list(e, &n);
        if (n != 4)
            s->nerr++;
        if (lv_ty_kind(t) != TY_ARRAY || lv_ty_kind(lv_ty_elem(t)) != TY_PRIM)
            s->nerr++;
        if (!lv_ty_len_val(t, &len) || len != 4)
            s->nerr++;
        break;
    }
    case HX_TUPLE: {
        const Type *t = lv_expr_type(e);

        s->ntuple++;
        if (lv_ty_tuple_n(t) != 2 || lv_ty_kind(lv_ty_tuple_at(t, 0)) != TY_PRIM)
            s->nerr++;
        if (lv_ty_tuple_at(t, 2) != NULL)
            s->nerr++;
        break;
    }
    case HX_MATCH: {
        const HirArm *arms;

        s->nmatch++;
        arms = lv_expr_arms(e, &n);
        if (!arms || n != 2)
            s->nerr++;
        if (lv_ty_kind(lv_expr_type(e)) != TY_PRIM)
            s->nerr++;
        break;
    }
    case HX_BINARY:
        switch (lv_expr_op(e)) {
        case BIN_ADD: s->nb_add++; break;
        case BIN_SUB: s->nb_sub++; break;
        case BIN_LT: s->nb_lt++; break;
        case BIN_GT: s->nb_gt++; break;
        default: break;
        }
        break;
    default:
        if (k >= HK_M3_BASE) {
            if (!lv_expr_core(e))
                s->nerr++;
            if (k == HK_FIELD_TUPLE)
                s->nfieldtuple++;
        }
        break;
    }
    if (lv_expr_d(e) != NULL)
        s->nerr++;
    walk_expr(lv_expr_a(e), s);
    walk_expr(lv_expr_b(e), s);
    walk_expr(lv_expr_c(e), s);
    v = lv_expr_list(e, &n);
    for (uint32_t i = 0; i < n; i++)
        walk_expr(v[i], s);
}

/* The initializer of the local called `name`, or NULL. */
static const HirExpr *let_init(const HirBlock *b, const TyCtx *tc, const char *name) {
    const HirStmt *const *v;
    uint32_t n;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirDef *d;

        if (lv_stmt_kind(v[i]) != HS_LET)
            continue;
        d = lv_pat_def(lv_stmt_pat(v[i]));
        if (d && strcmp(lv_def_text(tc, d), name) == 0)
            return lv_stmt_init(v[i]);
    }
    return NULL;
}

static const HirDef *let_def(const HirBlock *b, const TyCtx *tc, const char *name) {
    const HirStmt *const *v;
    uint32_t n;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirDef *d;

        if (lv_stmt_kind(v[i]) != HS_LET)
            continue;
        d = lv_pat_def(lv_stmt_pat(v[i]));
        if (d && strcmp(lv_def_text(tc, d), name) == 0)
            return d;
    }
    return NULL;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    Seen seen;
    const HirDef *const *items;
    const HirDef *const *hidden;
    uint32_t n;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    (void)prelude_load(s);
    u = load(s);
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    tctx = tc_for_sema(s)->tctx;

    /* ---- unit ---- */
    items = lv_unit_items(u, &n);
    CHECK_EQ_INT(n, 3);
    CHECK_EQ_INT(lv_def_kind(items[0]), DK_STRUCT);
    CHECK_EQ_INT(lv_def_kind(items[1]), DK_FN);
    CHECK_EQ_INT(lv_def_kind(items[2]), DK_FN);
    CHECK_EQ_STR(lv_def_text(tctx, items[0]), "P");
    CHECK_EQ_STR(lv_def_text(tctx, items[1]), "add");
    CHECK_EQ_STR(lv_def_text(tctx, items[2]), "f");
    CHECK_EQ_INT(lv_unit_name(u), 0);           /* built without a Module */
    hidden = lv_unit_hidden(u, &n);
    CHECK(hidden == NULL);
    CHECK_EQ_INT(n, 0);
    CHECK(!lv_unit_test_mode(u));

    /* ---- def and fn over `add` ---- */
    {
        const HirDef *fn = items[1];
        const HirDef *const *ps;
        const Type *ft;

        CHECK_EQ_INT(lv_def_kind(fn), DK_FN);
        CHECK_EQ_INT(lv_def_flags(fn) & DF_PUB, 0);
        CHECK(lv_def_unit(fn) == u);
        CHECK(!lv_def_is_generic(fn));
        CHECK_EQ_INT(lv_def_type(fn) ? lv_ty_kind(lv_def_type(fn)) : TY_ERR, TY_FN);

        ps = lv_fn_params(fn, &n);
        CHECK_EQ_INT(n, 2);
        CHECK_EQ_STR(lv_def_text(tctx, ps[0]), "a");
        CHECK_EQ_STR(lv_def_text(tctx, ps[1]), "b");
        CHECK_EQ_INT(lv_ty_kind(lv_def_type(ps[0])), TY_PRIM);
        CHECK_EQ_INT(lv_ty_prim(lv_def_type(ps[0])), P_I32);
        CHECK(lv_ty_is_ground(lv_def_type(ps[0])));
        CHECK(lv_fn_result(fn) && lv_ty_prim(lv_fn_result(fn)) == P_I32);
        CHECK(lv_fn_body(fn) != NULL);
        CHECK(lv_fn_flags2(fn) & F2_SIG_FINISHED);
        CHECK(lv_fn_self_def(fn) == NULL);

        ft = lv_def_type(fn);
        CHECK_EQ_INT(lv_ty_fn_nparams(ft), 2);
        CHECK(lv_ty_fn_param(ft, 0) && lv_ty_prim(lv_ty_fn_param(ft, 0)) == P_I32);
        CHECK(lv_ty_fn_result(ft) && lv_ty_prim(lv_ty_fn_result(ft)) == P_I32);
        CHECK(lv_ty_fn_param(ft, 2) == NULL);
        CHECK_EQ_INT(lv_ty_flags(ft) & TF_HAS_ERR, 0);
    }

    /* ---- struct P: adt decl round-trips ---- */
    CHECK_EQ_INT(lv_ty_kind(lv_def_type(items[0])), TY_ADT);
    CHECK(lv_ty_adt_decl(lv_def_type(items[0])) == (const void *)items[0]);
    CHECK(lv_ty_args(lv_def_type(items[0]), &n) == NULL);
    CHECK_EQ_INT(n, 0);

    /* ---- f: walk its body through lv_* only ---- */
    {
        const HirDef *fn = items[2];
        const HirBlock *body = lv_fn_body(fn);
        const HirDef *addef, *tdef, *pdef;
        const HirExpr *m;
        const HirArm *arms;

        CHECK_EQ_INT(lv_ty_fn_nparams(lv_def_type(fn)), 1);
        memset(&seen, 0, sizeof seen);
        seen.tc = tctx;
        walk_block(body, &seen);

        CHECK_EQ_INT(seen.nerr, 0);
        CHECK(seen.nlocal > 0);
        CHECK(seen.nint >= 8);
        CHECK_EQ_INT(seen.nfloat, 1);
        CHECK_EQ_INT(seen.nstr, 1);
        CHECK(seen.ncall >= 1);
        CHECK_EQ_INT(seen.nstructlit, 1);
        CHECK_EQ_INT(seen.narr, 1);
        CHECK_EQ_INT(seen.ntuple, 1);
        CHECK_EQ_INT(seen.nmatch, 1);
        CHECK(seen.nb_add >= 2);
        CHECK(seen.nb_sub >= 1);
        CHECK_EQ_INT(seen.nb_lt, 1);
        CHECK_EQ_INT(seen.nb_gt, 1);
        CHECK_EQ_INT(seen.nfieldtuple, 1);
        CHECK(seen.nlet >= 6);
        CHECK(seen.nassign >= 3);
        CHECK_EQ_INT(seen.nreturn, 1);
        CHECK_EQ_INT(seen.nif, 1);
        CHECK_EQ_INT(seen.nwhile, 1);
        CHECK_EQ_INT(seen.npat_bind, seen.nlet);

        /* the array and tuple locals keep their structured types */
        addef = let_def(body, tctx, "a");
        tdef = let_def(body, tctx, "t");
        CHECK(addef && tdef);
        CHECK_EQ_INT(lv_ty_kind(lv_def_type(addef)), TY_ARRAY);
        CHECK_EQ_INT(lv_ty_prim(lv_ty_elem(lv_def_type(addef))), P_I32);
        CHECK_EQ_INT(lv_ty_kind(lv_def_type(tdef)), TY_TUPLE);
        CHECK_EQ_INT(lv_ty_tuple_n(lv_def_type(tdef)), 2);
        {
            uint64_t len = 0;

            CHECK(lv_ty_len_val(lv_def_type(addef), &len));
            CHECK_EQ_U64(len, 4);
        }

        /* the match arms are visible to the emitter */
        m = let_init(body, tctx, "m");
        CHECK(m && lv_expr_kind(m) == HX_MATCH);
        arms = lv_expr_arms(m, &n);
        CHECK_EQ_INT(n, 2);
        CHECK_EQ_INT(lv_pat_kind(arms[0].pat), HP_LIT);
        CHECK(lv_pat_lit(arms[0].pat) != NULL);
        CHECK(lv_pat_fields(arms[0].pat, &n) == NULL);
        CHECK_EQ_INT(n, 0);
        CHECK(arms[1].pat == NULL);   /* `_` is stored as a null pattern */

        /* the struct local is an ADT naming P */
        pdef = let_def(body, tctx, "p");
        CHECK(pdef);
        CHECK(lv_ty_adt_decl(lv_def_type(pdef)) == (const void *)items[0]);
    }

    sema_free(s);
    TEST_MAIN_END()
}
