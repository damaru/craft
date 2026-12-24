/* Unit checks for gcroots_run (spec/language.md §11.4; spec/memory.md §1;
 * Q55, Q127): E013 for gc(T) with an owner payload and a GC closure or
 * gc.from_box moving an owner, E320/E013 for arena allocations, E012 for
 * free of a gc value, and the traced bit on RV_BOX of a GC-carrying
 * pointee. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "sema/hir.h"
#include "sir/intrin.h"

typedef struct Fix {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    HirDef *arena_ty;
    HirDef *arena_alloc;
    HirDef *arena_alloc_slice;
    HirDef *arena_try_alloc;
    HirDef *arena_try_alloc_slice;
} Fix;

static HirDef *mk_hdef(Fix *x, DefKind k, const char *name, HirDef *parent) {
    HirDef *d = arena_alloc(x->f.a, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = k;
    d->name = HB_sym(&x->f, name);
    d->parent = parent;
    d->pos = x->f.at;
    return d;
}

static void fix_open(Fix *x) {
    static const char text[] = "l1\nl2\nl3\nl4\nl5\nl6\n";

    memset(x, 0, sizeof *x);
    HB_init(&x->f);
    x->sm = srcmap_new();
    x->f.at.file = srcmap_add(x->sm, "gc.craft", text, strlen(text));
    x->f.at.off = 0;
    x->d = diags_new(x->sm);
    HB_cx(&x->f, &x->cx, x->d);
    x->arena_ty = mk_hdef(x, DK_STRUCT, "Arena", NULL);
    x->arena_alloc = mk_hdef(x, DK_METHOD, "alloc", x->arena_ty);
    x->arena_alloc_slice = mk_hdef(x, DK_METHOD, "alloc_slice", x->arena_ty);
    x->arena_try_alloc = mk_hdef(x, DK_METHOD, "try_alloc", x->arena_ty);
    x->arena_try_alloc_slice = mk_hdef(x, DK_METHOD, "try_alloc_slice", x->arena_ty);
}

static void fix_close(Fix *x) {
    diags_free(x->d);
    srcmap_free(x->sm);
    HB_free(&x->f);
}

static unsigned count_sub(const char *s, const char *sub) {
    unsigned n = 0;

    if (!s || !sub || !sub[0])
        return 0;
    while ((s = strstr(s, sub)) != NULL) {
        n++;
        s += strlen(sub);
    }
    return n;
}

static void codes(Fix *x, unsigned *e012, unsigned *e013, unsigned *e320) {
    char *buf = NULL;
    size_t len = 0;
    FILE *ms = open_memstream(&buf, &len);

    diags_print(x->d, ms, true);
    fclose(ms);
    if (e012)
        *e012 = count_sub(buf, "\"code\":\"E012\"");
    if (e013)
        *e013 = count_sub(buf, "\"code\":\"E013\"");
    if (e320)
        *e320 = count_sub(buf, "\"code\":\"E320\"");
    free(buf);
}

static void expect(Fix *x, int rc, unsigned e012, unsigned e013, unsigned e320) {
    unsigned a = 0, b = 0, c = 0;
    unsigned total = e012 + e013 + e320;

    CHECK_EQ_INT(rc, (int)total);
    CHECK_EQ_INT(diags_count(x->d, SEV_ERROR), total);
    codes(x, &a, &b, &c);
    CHECK_EQ_INT(a, e012);
    CHECK_EQ_INT(b, e013);
    CHECK_EQ_INT(c, e320);
}

/* A body with one local of TYPE and a single return. */
static int run_local(Fix *x, SirTy ty) {
    SirBody *b = HB_body(&x->f, "gc_body");
    SirBlock b0 = HB_block(b);

    b->entry = b0;
    (void)HB_local(&x->f, b, ty, "v", LF_VAR);
    HB_term(b, b0, HB_return(&x->f));
    HB_finish(b);
    return gcroots_run(&x->cx, b);
}

static void test_gc_payload(void) {
    Fix x;
    SirTy own_i, gc_own, gc_i, st_gc_own, arr_own;
    SirTy fs[1];
    int rc;

    /* gc(own(i32)): owner inside GC: E013. */
    fix_open(&x);
    own_i = HB_own(&x.f, x.f.t_i32);
    gc_own = HB_gc(&x.f, own_i);
    rc = run_local(&x, gc_own);
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);

    /* gc(i32): fine. */
    fix_open(&x);
    gc_i = HB_gc(&x.f, x.f.t_i32);
    rc = run_local(&x, gc_i);
    expect(&x, rc, 0, 0, 0);
    fix_close(&x);

    /* Nested through a struct field and an array: E013. */
    fix_open(&x);
    own_i = HB_own(&x.f, x.f.t_i32);
    gc_own = HB_gc(&x.f, own_i);
    fs[0] = gc_own;
    st_gc_own = HB_struct(&x.f, fs, 1);
    rc = run_local(&x, st_gc_own);
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);

    fix_open(&x);
    own_i = HB_own(&x.f, x.f.t_i32);
    gc_own = HB_gc(&x.f, own_i);
    arr_own = HB_array(&x.f, gc_own, 4);
    rc = run_local(&x, arr_own);
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);
}

static void test_free_gc(void) {
    Fix x;
    SirBody *b;
    SirLocal g;
    SirBlock b0, b1;
    SirOperand a[1];
    int rc;

    /* ST_FREE of a gc value is E012. */
    fix_open(&x);
    b = HB_body(&x.f, "free_gc");
    g = HB_local(&x.f, b, HB_gc(&x.f, x.f.t_i32), "g", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_free(&x.f, HB_place(&x.f, b, g), 0));
    HB_term(b, b0, HB_return(&x.f));
    HB_finish(b);
    rc = gcroots_run(&x.cx, b);
    expect(&x, rc, 1, 0, 0);
    fix_close(&x);

    /* IN_FREE of a gc value is E012. */
    fix_open(&x);
    b = HB_body(&x.f, "free_gc_intrin");
    g = HB_local(&x.f, b, HB_gc(&x.f, x.f.t_i32), "g", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    a[0] = HB_op_copy(&x.f, b, g);
    HB_term(b, b0, HB_intrin_call(&x.f, IN_FREE, a, 1, HB_no_place(), b1,
                                  NULL, 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    rc = gcroots_run(&x.cx, b);
    expect(&x, rc, 1, 0, 0);
    fix_close(&x);
}

static void test_traced_box(void) {
    Fix x;
    SirBody *b;
    SirLocal out, src;
    SirBlock b0;
    SirOperand op;
    SirRvalue rv;
    int rc;

    fix_open(&x);
    b = HB_body(&x.f, "boxed");
    {
        SirTy gci = HB_gc(&x.f, x.f.t_i32);
        SirTy ty = HB_own(&x.f, gci);

        out = HB_local(&x.f, b, ty, "o", LF_VAR);
        src = HB_local(&x.f, b, gci, "g", LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        op = HB_op_copy(&x.f, b, src);
        rv = HB_rv_box(&x.f, ty, op, false);
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, out), rv, 0));
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        CHECK_EQ_INT(b->blocks[b0].stmt[0].u.assign.rv.traced, 0);
        rc = gcroots_run(&x.cx, b);
        expect(&x, rc, 0, 0, 0);
        CHECK_EQ_INT(b->blocks[b0].stmt[0].u.assign.rv.traced, 1);
    }
    fix_close(&x);

    /* A non-GC-carrying box stays untraced. */
    fix_open(&x);
    b = HB_body(&x.f, "boxed_plain");
    {
        SirTy ty = HB_own(&x.f, x.f.t_i32);

        out = HB_local(&x.f, b, ty, "o", LF_VAR);
        src = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        op = HB_op_copy(&x.f, b, src);
        rv = HB_rv_box(&x.f, ty, op, false);
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, out), rv, 0));
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        rc = gcroots_run(&x.cx, b);
        expect(&x, rc, 0, 0, 0);
        CHECK_EQ_INT(b->blocks[b0].stmt[0].u.assign.rv.traced, 0);
    }
    fix_close(&x);
}

static void test_gc_closure(void) {
    Fix x;
    SirBody *b;
    SirLocal cap, out;
    SirBlock b0;
    SirOperand op;
    SirRvalue rv;
    int rc;

    /* A gc closure capturing an owner is E013. */
    fix_open(&x);
    b = HB_body(&x.f, "gc_closure");
    {
        SirTy fn = HB_ty_new(&x.f, STK_FN);
        const HbTy **a = arena_alloc(x.f.a, sizeof *a);

        a[0] = (const HbTy *)x.f.t_i32;
        HB_tyof(fn)->args = (const HbTy *const *)a;
        HB_tyof(fn)->nargs = 1;
        cap = HB_local(&x.f, b, HB_own(&x.f, x.f.t_i32), "o", LF_VAR);
        out = HB_local(&x.f, b, HB_wrap(&x.f, STK_CLOSURE_GC, fn), "c",
                       LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        op = HB_op_copy(&x.f, b, cap);
        rv = HB_rv_closure(&x.f, b->locals[out].ty, 0, &op, 1);
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, out), rv, 0));
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        rc = gcroots_run(&x.cx, b);
        expect(&x, rc, 0, 1, 0);
    }
    fix_close(&x);

    /* Capturing a plain value is fine. */
    fix_open(&x);
    b = HB_body(&x.f, "gc_closure_ok");
    {
        SirTy fn = HB_ty_new(&x.f, STK_FN);
        const HbTy **a = arena_alloc(x.f.a, sizeof *a);

        a[0] = (const HbTy *)x.f.t_i32;
        HB_tyof(fn)->args = (const HbTy *const *)a;
        HB_tyof(fn)->nargs = 1;
        cap = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
        out = HB_local(&x.f, b, HB_wrap(&x.f, STK_CLOSURE_GC, fn), "c",
                       LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        op = HB_op_copy(&x.f, b, cap);
        rv = HB_rv_closure(&x.f, b->locals[out].ty, 0, &op, 1);
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, out), rv, 0));
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        rc = gcroots_run(&x.cx, b);
        expect(&x, rc, 0, 0, 0);
    }
    fix_close(&x);
}

static int run_alloc(Fix *x, HirDef *def, SirTy ret_ty, SirTy targ) {
    SirBody *b = HB_body(&x->f, "arena_alloc");
    SirLocal dst;
    SirBlock b0, b1;
    SirTerm t;
    int rc;

    dst = HB_local(&x->f, b, ret_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    t = HB_call(&x->f, HB_callee_fn(SIR_NONE, NULL), NULL, 0,
                HB_place(&x->f, b, dst), b1, NULL, 0);
    t.u.call.callee.def = def;
    if (targ) {
        SirTy *ta = (SirTy *)arena_alloc(x->f.a, sizeof *ta);

        ta[0] = targ;
        t.u.call.callee.targs = ta;
        t.u.call.callee.ntargs = 1;
    }
    HB_term(b, b0, t);
    HB_term(b, b1, HB_return(&x->f));
    HB_finish(b);
    rc = gcroots_run(&x->cx, b);
    return rc;
}

static void test_arena_alloc(void) {
    Fix x;
    int rc;

    /* alloc of own(i32) via the return type: E320. */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_alloc, HB_mut(&x.f, HB_own(&x.f, x.f.t_i32)),
                   NULL);
    expect(&x, rc, 0, 0, 1);
    fix_close(&x);

    /* alloc_slice of gc(i32) via the type argument: E013. */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_alloc_slice,
                   HB_slice_mut(&x.f, x.f.t_i32),
                   HB_gc(&x.f, x.f.t_i32));
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);

    /* try_alloc of own(i32): E320 (type arg, even though the return type is
       Result and is not unwrapped). */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_try_alloc, HB_mut(&x.f, x.f.t_i32),
                   HB_own(&x.f, x.f.t_i32));
    expect(&x, rc, 0, 0, 1);
    fix_close(&x);

    /* try_alloc_slice of gc(i32): E013. */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_try_alloc_slice,
                   HB_slice_mut(&x.f, x.f.t_i32),
                   HB_gc(&x.f, x.f.t_i32));
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);

    /* try_alloc of i32 and try_alloc_slice of i32: fine. */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_try_alloc, HB_mut(&x.f, x.f.t_i32), NULL);
    expect(&x, rc, 0, 0, 0);
    fix_close(&x);
    fix_open(&x);
    rc = run_alloc(&x, x.arena_try_alloc_slice,
                   HB_slice_mut(&x.f, x.f.t_i32), NULL);
    expect(&x, rc, 0, 0, 0);
    fix_close(&x);

    /* alloc of i32: fine. */
    fix_open(&x);
    rc = run_alloc(&x, x.arena_alloc, HB_mut(&x.f, x.f.t_i32), NULL);
    expect(&x, rc, 0, 0, 0);
    fix_close(&x);
}

static void test_gc_from_box(void) {
    Fix x;
    SirBody *b;
    SirLocal p;
    SirBlock b0, b1;
    SirOperand a[1];
    int rc;

    fix_open(&x);
    b = HB_body(&x.f, "from_box");
    p = HB_local(&x.f, b, HB_own(&x.f, HB_own(&x.f, x.f.t_i32)), "p",
                 LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    a[0] = HB_op_copy(&x.f, b, p);
    HB_term(b, b0, HB_intrin_call(&x.f, IN_GC_FROM_BOX, a, 1, HB_no_place(),
                                  b1, NULL, 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    rc = gcroots_run(&x.cx, b);
    expect(&x, rc, 0, 1, 0);
    fix_close(&x);
}

int main(void) {
    test_gc_payload();
    test_free_gc();
    test_traced_box();
    test_gc_closure();
    test_arena_alloc();
    test_gc_from_box();
    TEST_MAIN_END();
}
