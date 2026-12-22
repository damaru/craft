/* M5e e32 unit checks: diagnostic classification of universal-region and
 * escape errors (src/check/escape.c, temps.c, conflict.c; spec/borrow-checker.md
 * §10.5-§10.6, §10.12; compiler/docs/sir.md "Diagnostic classification"):
 *   - E010 for a universal lifetime relation the bounds do not give (and the
 *     declared bound that suppresses it);
 *   - E017 for a local borrow reaching a universal region and for a loan live
 *     at its source's StorageDead;
 *   - E001 when the same escape flows through a store to a `mut` parameter;
 *   - E014 for a stack closure capture that escapes and for a borrow captured
 *     by an own/gc closure;
 *   - E010 for a borrow of a temporary past its scope (with the binding
 *     note), not a drop-conflict E001. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "base/diag.h"
#include "check/check.h"
#include "check/escape.h"
#include "check/region.h"
#include "check/temps.h"
#include "sir/bits.h"

typedef struct AFx {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    FileId fa;
    uint32_t next_off;
} AFx;

static void fxa_init(AFx *t) {
    static const char *txt =
        "0123456789\n0123456789\n0123456789\n0123456789\n"
        "0123456789\n0123456789\n0123456789\n0123456789\n";

    memset(t, 0, sizeof *t);
    HB_init(&t->f);
    t->sm = srcmap_new();
    t->fa = srcmap_add(t->sm, "a.craft", txt, strlen(txt));
    t->f.at.file = t->fa;
    t->f.at.off = 0;
    t->d = diags_new(t->sm);
    HB_cx(&t->f, &t->cx, t->d);
    t->next_off = 2;
}

static void fxa_free(AFx *t) {
    diags_free(t->d);
    srcmap_free(t->sm);
    HB_free(&t->f);
}

static void st_pos(AFx *t, SirStmt *s) {
    s->org.pos.file = t->fa;
    s->org.pos.off = t->next_off;
    t->next_off += 2;
    if (t->next_off > 100)
        t->next_off = 2;
}

static void term_pos(AFx *t, SirTerm *tm) {
    tm->org.pos.file = t->fa;
    tm->org.pos.off = t->next_off;
    t->next_off += 2;
    if (t->next_off > 100)
        t->next_off = 2;
}

static char *diag_text(AFx *t) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    diags_print(t->d, m, false);
    fclose(m);
    return buf;
}

/* A ref type whose single region slot is named lifetime ID. */
static SirTy param_ref_ty(Hb *f, const char *name, uint32_t id) {
    SirTy t = HB_ty_named(f, STK_REF, name);
    SirSlot sl = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, id);

    HB_set_slots(f, t, &sl, 1, NULL);
    return t;
}

/* A ref type whose single region slot is a fresh body-local (elided). */
static SirTy elided_ref_ty(Hb *f, const char *name) {
    SirTy t = HB_ty_named(f, STK_REF, name);
    SirSlot sl = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);

    HB_set_slots(f, t, &sl, 1, NULL);
    return t;
}

/* A signature with NLIFE lifetime parameters named NAMES (and optional
 * bounds, each longer:shorter by lifetime index). */
static SirSig *life_sig(Hb *f, const char *const *names, uint32_t nlife,
                        const SigBound *bounds, uint32_t nbounds) {
    SirSig *sig = HB_sig(f, NULL);
    Sym *ln = nlife ? arena_alloc(f->a, (size_t)nlife * sizeof *ln) : NULL;

    memset(sig, 0, sizeof *sig);
    for (uint32_t i = 0; i < nlife; i++)
        ln[i] = HB_sym(f, names[i]);
    sig->nlife = nlife;
    sig->life_name = ln;
    if (bounds && nbounds) {
        SigBound *b = arena_alloc(f->a, (size_t)nbounds * sizeof *b);

        memcpy(b, bounds, (size_t)nbounds * sizeof *b);
        sig->nbound = nbounds;
        sig->bound = b;
    }
    return sig;
}

static int run_regions_escape(AFx *t, SirBody *b, RegionCx *rcx,
                              LoanFlow *lf) {
    int rc;

    memset(rcx, 0, sizeof *rcx);
    memset(lf, 0, sizeof *lf);
    rc = regions_run(&t->cx, b, rcx, lf);
    CHECK_EQ_INT(rc, 0);
    if (rc != 0)
        return -1;
    return escape_run(&t->cx, b, rcx, lf);
}

static void expect_has(AFx *t, const char *needle) {
    char *txt = diag_text(t);

    if (!txt || strstr(txt, needle) == NULL)
        fprintf(stderr, "missing diagnostic text: %s\n----\n%s\n", needle,
                txt ? txt : "(null)");
    CHECK(txt && strstr(txt, needle) != NULL);
    free(txt);
}

static void expect_lacks(AFx *t, const char *needle) {
    char *txt = diag_text(t);

    CHECK(txt && strstr(txt, needle) == NULL);
    free(txt);
}

/* ---- E010: missing universal outlives bound ---- */

static void run_e010_case(int bound_variant) {
    /* bound_variant: 0 none, 1 declared b: a, 2 declared a: b (wrong way). */
    AFx t;
    SirBody *b;
    SirTy ref_a, ref_b;
    SirLocal ret, r;
    SirBlock b0;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    const char *names[2] = { "a", "b" };
    SigBound bnd;
    int rc;

    fxa_init(&t);
    ref_a = param_ref_ty(&t.f, "ref_a", 0);
    ref_b = param_ref_ty(&t.f, "ref_b", 1);
    b = HB_body(&t.f, "e010");
    memset(&bnd, 0, sizeof bnd);
    if (bound_variant == 1) {
        bnd.longer = 1;
        bnd.shorter = 0;
    } else {
        bnd.longer = 0;
        bnd.shorter = 1;
    }
    b->sig = life_sig(&t.f, names, 2, bound_variant ? &bnd : NULL,
                      bound_variant ? 1u : 0u);
    ret = HB_local(&t.f, b, ref_a, "<ret>", LF_RET);
    r = HB_local(&t.f, b, ref_b, "r", LF_ARG);
    b0 = HB_block(b);
    b->entry = b0;
    /* ret = r: returning ref(b) where ref(a) is expected needs b: a. */
    s = HB_st_assign(&t.f, HB_place(&t.f, b, ret),
                     HB_rv_use(&t.f, ref_a,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    if (bound_variant == 1) {
        CHECK_EQ_INT(rc, 0);
        expect_lacks(&t, "E010");
    } else {
        CHECK_EQ_INT(rc, 1);
        expect_has(&t, "E010");
        expect_has(&t, "lifetime `b` does not outlive lifetime `a`");
        expect_has(&t, "b: a");
    }
    fxa_free(&t);
}

static void test_e010_universal(void) {
    run_e010_case(0);
    run_e010_case(1);
    run_e010_case(2);
}

/* ---- E017: local borrow reaches the result lifetime ---- */

static void test_e017_universal_return(void) {
    AFx t;
    SirBody *b;
    SirTy ref_a;
    SirLocal ret, x;
    SirBlock b0;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    const char *names[1] = { "a" };
    int rc;

    fxa_init(&t);
    ref_a = param_ref_ty(&t.f, "ref_a", 0);
    b = HB_body(&t.f, "e017_return");
    b->sig = life_sig(&t.f, names, 1, NULL, 0);
    ret = HB_local(&t.f, b, ref_a, "<ret>", LF_RET);
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                HB_place(&t.f, b, x));
    /* <ret> = &x: the local borrow flows into the result lifetime ref(a). */
    s = HB_st_assign(&t.f, HB_place(&t.f, b, ret),
                     HB_rv_ref(&t.f, ref_a, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    expect_has(&t, "E017");
    expect_has(&t, "borrow of local `x` outlives its source");
    fxa_free(&t);
}

/* ---- E017: loan live at the source's StorageDead ---- */

static void test_e017_storage_dead(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, tmpl, r, out;
    SirBlock b0;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    int rc;

    fxa_init(&t);
    ref_ty = elided_ref_ty(&t.f, "ref");
    b = HB_body(&t.f, "e017_dead");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    tmpl = HB_local(&t.f, b, ref_ty, "t", LF_TEMP);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    out = HB_local(&t.f, b, t.f.t_i32, "out", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    /* P0: x = 0; P1: t = &x; P2: r = t; P3: StorageDead x; P4: out = r. */
    s = HB_st_assign(&t.f, HB_place(&t.f, b, x),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tmpl),
                     HB_rv_ref(&t.f, ref_ty, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_use(&t.f, ref_ty,
                               HB_op_copy(&t.f, b, tmpl)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_storage(&t.f, x, false, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, out),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    expect_has(&t, "E017");
    expect_has(&t, "still live when the source's storage ends");
    fxa_free(&t);
}

/* ---- E001 vs E017: store through a mut parameter ---- */

static void run_store_case(bool mut_arg) {
    AFx t;
    SirBody *b;
    SirTy ref_el, ref_a, st_ty, mut_ty;
    SirSlot it_slots[2];
    SirLocal it, x, tmpl;
    SirBlock b0;
    SirPlace it_field;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    const char *names[1] = { "a" };
    int rc;

    fxa_init(&t);
    ref_el = elided_ref_ty(&t.f, "ref_el");
    ref_a = param_ref_ty(&t.f, "ref_a", 0);
    st_ty = HB_struct(&t.f, &ref_a, 1);
    mut_ty = HB_mut(&t.f, st_ty);
    it_slots[0] = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, 0);
    it_slots[1] = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, 0);
    HB_set_slots(&t.f, mut_ty, it_slots, 2, NULL);

    b = HB_body(&t.f, mut_arg ? "e001_store_mut" : "e017_store_var");
    b->sig = life_sig(&t.f, names, 1, NULL, 0);
    it = HB_local(&t.f, b, mut_ty, "it", mut_arg ? LF_ARG : LF_VAR);
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    tmpl = HB_local(&t.f, b, ref_el, "t", LF_TEMP);
    b0 = HB_block(b);
    b->entry = b0;
    /* P0: t = &x (a local borrow). */
    l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tmpl),
                     HB_rv_ref(&t.f, ref_el, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    /* P1: it.*.d = t: the store into the field of it (mut(a, S)). */
    it_field = HB_field(&t.f, b,
                        HB_deref(&t.f, b, HB_place(&t.f, b, it), mut_ty),
                        0, st_ty);
    s = HB_st_assign(&t.f, it_field,
                     HB_rv_use(&t.f, ref_a,
                               HB_op_copy(&t.f, b, tmpl)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    if (mut_arg) {
        expect_has(&t, "E001");
        expect_has(&t, "cannot store a borrow of local `x` through a `mut` parameter");
    } else {
        expect_has(&t, "E017");
        expect_lacks(&t, "E001");
    }
    fxa_free(&t);
}

static void test_e001_store_through_mut(void) {
    run_store_case(true);
    run_store_case(false);
}

/* ---- E014: closure capture escapes ---- */

static void test_e014_stack_closure(void) {
    AFx t;
    SirBody *b;
    SirTy ref_el, clo_ty;
    SirSlot clo_sl;
    SirLocal x, tmpl, clo;
    SirBlock b0;
    SirOperand cap;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    const char *names[1] = { "a" };
    int rc;

    fxa_init(&t);
    ref_el = elided_ref_ty(&t.f, "ref_el");
    clo_ty = HB_ty_named(&t.f, STK_CLOSURE_REF, "closure_ref");
    clo_sl = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, 0);
    HB_set_slots(&t.f, clo_ty, &clo_sl, 1, NULL);

    b = HB_body(&t.f, "e014_stack");
    b->sig = life_sig(&t.f, names, 1, NULL, 0);
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    tmpl = HB_local(&t.f, b, ref_el, "t", LF_TEMP);
    clo = HB_local(&t.f, b, clo_ty, "clo", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    /* P0: capture temp = &x with a closure-capture loan. */
    l = HB_loan(&t.f, b, SB_SHARED, LV_CAPTURE, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tmpl),
                     HB_rv_ref(&t.f, ref_el, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    /* P1: clo = closure capture temp (stack closure lifetime a). */
    cap = HB_op_copy(&t.f, b, tmpl);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, clo),
                     HB_rv_closure(&t.f, clo_ty, 0, &cap, 1), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    expect_has(&t, "E014");
    expect_has(&t, "closure outlives the captured borrow of `x`");
    fxa_free(&t);
}

static void test_e014_own_closure(void) {
    AFx t;
    SirBody *b;
    SirTy ref_el, clo_ty;
    SirLocal x, tmpl, clo;
    SirBlock b0;
    SirOperand cap;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    int rc;

    fxa_init(&t);
    ref_el = elided_ref_ty(&t.f, "ref_el");
    clo_ty = HB_ty_named(&t.f, STK_CLOSURE_OWN, "closure_own");

    b = HB_body(&t.f, "e014_own");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    tmpl = HB_local(&t.f, b, ref_el, "t", LF_TEMP);
    clo = HB_local(&t.f, b, clo_ty, "clo", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_SHARED, LV_CAPTURE, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tmpl),
                     HB_rv_ref(&t.f, ref_el, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    cap = HB_op_copy(&t.f, b, tmpl);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, clo),
                     HB_rv_closure(&t.f, clo_ty, 0, &cap, 1), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    rc = run_regions_escape(&t, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    expect_has(&t, "E014");
    expect_has(&t, "captured by an `own` or `gc` closure");
    fxa_free(&t);
}

/* ---- E010: borrow of a temporary past its scope ---- */

static void test_temp_borrow_e010(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal tmp, r, out;
    SirBlock b0;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    RegionCx rcx;
    LoanFlow lf;
    int rc;

    fxa_init(&t);
    ref_ty = elided_ref_ty(&t.f, "ref");
    b = HB_body(&t.f, "temp_escape");
    tmp = HB_local(&t.f, b, t.f.t_i32, "tmp", LF_TEMP);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    out = HB_local(&t.f, b, t.f.t_i32, "out", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    /* P0: r = &tmp; P1: drop tmp (scope end); P2: StorageDead tmp;
     * P3: out = r. */
    l = HB_loan(&t.f, b, SB_SHARED, LV_TEMP_BORROW, false,
                HB_place(&t.f, b, tmp));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_SHARED,
                               HB_place(&t.f, b, tmp), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_drop(&t.f, HB_place(&t.f, b, tmp), DROP_TEMP, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_storage(&t.f, tmp, false, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, out),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&t.cx, b, &rcx, &lf), 0);
    /* conflict_run runs the conflict matrix and then escape_run/temps_run.
     * The temporary's drop must be reported as E010, not E001. */
    rc = conflict_run(&t.cx, b, &rcx, &lf);
    CHECK_EQ_INT(rc, 1);
    expect_has(&t, "E010");
    expect_has(&t, "borrow of a temporary outlives the temporary's scope");
    expect_has(&t, "bind the temporary's owner");
    expect_lacks(&t, "E001");
    fxa_free(&t);
}

int main(void) {
    test_e010_universal();
    test_e017_universal_return();
    test_e017_storage_dead();
    test_e001_store_through_mut();
    test_e014_stack_closure();
    test_e014_own_closure();
    test_temp_borrow_e010();
    TEST_MAIN_END();
}
