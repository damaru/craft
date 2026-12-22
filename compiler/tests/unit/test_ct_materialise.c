#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct_materialise.h"
#include "ct/value.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "syntax/ast_priv.h"
#include "syntax/parser.h"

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
    (void)unit_process(s, u);
    return u;
}

static CtVal *val_new(Sema *s, CtKind k) {
    CtVal *v = arena_alloc(s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = k;
    return v;
}

static CtVal *val_int(Sema *s, int64_t x, int bits, bool sgn) {
    CtVal *v = val_new(s, CV_INT);

    v->bits = (int8_t)bits;
    v->sgn = sgn;
    v->as.i = x;
    return v;
}

static Expansion run(Sema *s, HirUnit *u, const CtVal *v) {
    Expansion out;
    char spell[64];
    int rc;

    memset(&out, 0, sizeof out);
    out.unit = u;
    out.scope = u->scope;
    out.seq = UINT32_MAX;
    rc = ct_materialise(s, v, u->scope, &out);
    CHECK_EQ_INT(rc, 0);
    CHECK(out.out_expr != NULL);
    CHECK(out.out_expr && out.out_expr->ty != NULL);
    if (out.out_expr && out.out_expr->ty) {
        ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
        printf("  %s: %s\n", ctv_kind_name(v->k), spell);
    }
    return out;
}

int main(void) {
    Sema *s = sema_new(NULL);
    HirUnit *u = load(s, "struct S { x: i32 }\nfn f(a: i32) -> i32 { return a; }\n");
    char spell[64];
    Expansion out;
    CtVal *v;
    CtVal *elems;

    /* integer: i32 literal, value and exact type */
    v = val_int(s, 42, 32, true);
    out = run(s, u, v);
    CHECK_EQ_INT(out.out_expr->kind, HX_INT);
    CHECK_EQ_U64(out.out_expr->lit.u.i.mag, 42);
    ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
    CHECK_EQ_STR(spell, "i32");

    /* negative integer: magnitude plus a unary minus node, as HIR spells it */
    v = val_int(s, -5, 32, true);
    out = run(s, u, v);
    CHECK_EQ_INT(out.out_expr->kind, HX_UNARY);
    CHECK_EQ_INT(out.out_expr->op, UN_NEG);
    CHECK_EQ_U64(out.out_expr->a->lit.u.i.mag, 5);
    ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
    CHECK_EQ_STR(spell, "i32");

    /* bool */
    v = val_new(s, CV_BOOL);
    v->as.b = true;
    out = run(s, u, v);
    CHECK_EQ_INT(out.out_expr->kind, HX_BOOL);
    CHECK(out.out_expr->lit.u.b);
    ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
    CHECK_EQ_STR(spell, "bool");

    /* char */
    v = val_new(s, CV_CHAR);
    v->as.ch = (uint32_t)'Z';
    out = run(s, u, v);
    CHECK_EQ_INT(out.out_expr->kind, HX_CHAR);
    CHECK_EQ_INT((int)out.out_expr->lit.u.ch, 'Z');
    ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
    CHECK_EQ_STR(spell, "char");

    /* str with an embedded NUL: all three bytes survive */
    {
        static const char raw[] = { 'a', 0, 'b' };

        v = val_new(s, CV_STR);
        v->as.s.p = raw;
        v->as.s.n = sizeof raw;
        out = run(s, u, v);
        CHECK_EQ_INT(out.out_expr->kind, HX_STR);
        CHECK_EQ_U64(out.out_expr->lit.u.s.n, 3);
        CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[0], 'a');
        CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[1], 0);
        CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[2], 'b');
        ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
        CHECK_EQ_STR(spell, "str(static)");
    }

    /* a u8 array: HX_CTBYTES with type [N]u8 and the bytes inline */
    elems = arena_alloc(s->arena, 3 * sizeof *elems);
    memset(elems, 0, 3 * sizeof *elems);
    for (int i = 0; i < 3; i++) {
        elems[i] = *val_int(s, i + 1, 8, false);
    }
    v = val_new(s, CV_ARRAY);
    v->as.arr.v = elems;
    v->as.arr.n = 3;
    out = run(s, u, v);
    CHECK_EQ_INT(out.out_expr->kind, HX_CTBYTES);
    CHECK_EQ_U64(out.out_expr->lit.u.s.n, 3);
    CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[0], 1);
    CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[1], 2);
    CHECK_EQ_INT((int)out.out_expr->lit.u.s.p[2], 3);
    ty_str_buf(tc_for_sema(s)->tctx, out.out_expr->ty, spell, sizeof spell);
    CHECK_EQ_STR(spell, "[3]u8");

    sema_free(s);
    TEST_MAIN_END()
}
