/* M5e e30 unit checks: the 6x2 loan-conflict matrix, place overlap and
 * disjointness (fields, constant and run-time index places), and reborrow
 * cases through an exclusive view (src/check/conflict.c,
 * conflict_rules.c, access.c).  Hand-built SIR with a mock TyView; conflicts
 * are driven by conflict_run with the live-loan set supplied at block entry,
 * as in test_chk_access.c. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "check/access.h"
#include "check/check.h"
#include "check/region.h"
#include "check/regvars.h"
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

/* Run conflict_run with the given live/active loans at the entry of block 0
 * and a zeroed (absent) region table, so no loan is region-filtered. */
static int run_flow(AFx *t, SirBody *b, const SirLoan *scope, uint32_t nscope,
                    const SirLoan *active, uint32_t nact) {
    LoanFlow lf;
    RegionCx rcx;
    Bits *ins, *act;
    uint32_t i;

    ins = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *ins);
    act = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *act);
    for (i = 0; i < b->nblocks; i++) {
        ins[i] = *bits_new(t->f.a, b->nloans);
        act[i] = *bits_new(t->f.a, b->nloans);
    }
    for (i = 0; i < nscope; i++)
        bits_set(&ins[0], scope[i]);
    for (i = 0; i < nact; i++)
        bits_set(&act[0], active[i]);
    memset(&lf, 0, sizeof lf);
    lf.in_scope_entry = ins;
    lf.active_entry = act;
    memset(&rcx, 0, sizeof rcx);
    return conflict_run(&t->cx, b, &rcx, &lf);
}

enum {
    ACT_READ,
    ACT_SHARED,
    ACT_WRITE,
    ACT_MUT,
    ACT_MOVE,
    ACT_FREE,
    ACT_DROP,
    ACT_COUNT
};

static const char *act_name(int act) {
    switch (act) {
    case ACT_READ: return "read";
    case ACT_SHARED: return "shared-borrow";
    case ACT_WRITE: return "write";
    case ACT_MUT: return "exclusive-borrow";
    case ACT_MOVE: return "move";
    case ACT_FREE: return "free";
    case ACT_DROP: return "drop";
    default: return "?";
    }
}

/* Build the single action statement on TARGET and run conflict_run with the
 * existing live loans in SCOPE/ACTIVE.  R is the borrow destination local and
 * Y the value destination local. */
static int run_action_fx(AFx *t, SirBody *b, SirBlock b0, SirLocal y,
                         SirLocal r, int act, SirPlace target,
                         const SirLoan *scope, uint32_t nscope,
                         const SirLoan *active, uint32_t nact) {
    SirStmt s;
    SirLoan lnew = SIR_NONE;

    b->entry = b0;
    switch (act) {
    case ACT_READ:
        s = HB_st_assign(&t->f, HB_place(&t->f, b, y),
                         HB_rv_use(&t->f, t->f.t_i32,
                                   HB_op_place(target, t->f.t_i32,
                                               SO_COPY)), 0);
        break;
    case ACT_WRITE:
        s = HB_st_assign(&t->f, target,
                         HB_rv_use(&t->f, t->f.t_i32,
                                   HB_op_const(t->f.t_i32)), 0);
        break;
    case ACT_MOVE:
        s = HB_st_assign(&t->f, HB_place(&t->f, b, y),
                         HB_rv_use(&t->f, t->f.t_i32,
                                   HB_op_place(target, t->f.t_i32,
                                               SO_MOVE)), 0);
        break;
    case ACT_FREE:
        s = HB_st_free(&t->f, target, 0);
        break;
    case ACT_DROP:
        s = HB_st_drop(&t->f, target, DROP_SCOPE, 0);
        break;
    case ACT_SHARED:
    case ACT_MUT:
        lnew = HB_loan(&t->f, b, act == ACT_SHARED ? SB_SHARED : SB_MUT,
                       LV_USER, false, target);
        s = HB_st_assign(&t->f, HB_place(&t->f, b, r),
                         HB_rv_ref(&t->f, t->f.t_i32,
                                   act == ACT_SHARED ? SB_SHARED : SB_MUT,
                                   target, lnew), 0);
        break;
    default:
        memset(&s, 0, sizeof s);
        s.kind = ST_ASSIGN;
        s.org = HB_org(&t->f);
        break;
    }
    st_pos(t, &s);
    HB_stmt(b, b0, s);
    {
        SirTerm tm = HB_return(&t->f);

        term_pos(t, &tm);
        HB_term(b, b0, tm);
    }
    HB_finish(b);
    return run_flow(t, b, scope, nscope, active, nact);
}

/* ---- full 6x2 matrix ---- */

static void test_matrix_full(void) {
    static const int want_shared[ACT_COUNT] = {
        /* READ */ 0, /* SHARED */ 0, /* WRITE */ 1, /* MUT */ 1,
        /* MOVE */ 1, /* FREE */ 1, /* DROP */ 1
    };
    static const int want_mut[ACT_COUNT] = {
        /* READ */ 1, /* SHARED */ 1, /* WRITE */ 1, /* MUT */ 1,
        /* MOVE */ 1, /* FREE */ 1, /* DROP */ 1
    };
    int lk, act;

    for (lk = 0; lk < 2; lk++) {
        for (act = 0; act < ACT_COUNT; act++) {
            AFx t;
            SirBody *b;
            SirLocal x, y, r;
            SirBlock b0;
            SirLoan l;
            int rc;
            int want = lk == 0 ? want_shared[act] : want_mut[act];

            fxa_init(&t);
            b = HB_body(&t.f, "matrix");
            x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
            y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
            r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
            b0 = HB_block(b);
            l = HB_loan(&t.f, b, lk == 0 ? SB_SHARED : SB_MUT, LV_USER,
                        false, HB_place(&t.f, b, x));
            rc = run_action_fx(&t, b, b0, y, r, act,
                               HB_place(&t.f, b, x), &l, 1, &l, 1);
            if (rc != want) {
                fprintf(stderr, "matrix %s/%s: rc=%d want=%d\n",
                        lk == 0 ? "shared" : "mut", act_name(act), rc,
                        want);
            }
            CHECK_EQ_INT(rc, want);
            if (want) {
                char *txt = diag_text(&t);
                char needle[16];

                snprintf(needle, sizeof needle, "E001");
                CHECK(txt && strstr(txt, needle) != NULL);
                free(txt);
            }
            fxa_free(&t);
        }
    }
}

/* ---- overlapping and disjoint struct fields ---- */

static void test_field_overlap_and_disjoint(void) {
    int lk, act;

    for (lk = 0; lk < 2; lk++) {
        for (act = 0; act < ACT_COUNT; act++) {
            AFx t;
            SirBody *b;
            SirTy ft, st, fields[2];
            SirLocal x, y, r;
            SirBlock b0;
            SirPlace f0, f1;
            SirLoan l;
            int rc;

            /* Loan on x.0, access x.1: disjoint for both loan kinds. */
            fxa_init(&t);
            ft = t.f.t_i32;
            fields[0] = ft;
            fields[1] = ft;
            st = HB_struct(&t.f, fields, 2);
            b = HB_body(&t.f, "disjoint");
            x = HB_local(&t.f, b, st, "x", LF_VAR);
            y = HB_local(&t.f, b, ft, "y", LF_VAR);
            r = HB_local(&t.f, b, ft, "r", LF_VAR);
            b0 = HB_block(b);
            f0 = HB_field(&t.f, b, HB_place(&t.f, b, x), 0, st);
            f1 = HB_field(&t.f, b, HB_place(&t.f, b, x), 1, st);
            l = HB_loan(&t.f, b, lk == 0 ? SB_SHARED : SB_MUT, LV_USER,
                        false, f0);
            rc = run_action_fx(&t, b, b0, y, r, act, f1, &l, 1, &l, 1);
            CHECK_EQ_INT(rc, 0);
            fxa_free(&t);
        }
    }

    /* Root overlaps a projected field in both directions. */
    for (lk = 0; lk < 2; lk++) {
        for (act = 0; act < ACT_COUNT; act++) {
            int want = lk == 0 ? (act == ACT_READ || act == ACT_SHARED ? 0 : 1)
                               : 1;
            AFx t;
            SirBody *b;
            SirTy ft, st, fields[2];
            SirLocal x, y, r;
            SirBlock b0;
            SirPlace f0;
            SirLoan l;
            int rc;

            fxa_init(&t);
            ft = t.f.t_i32;
            fields[0] = ft;
            fields[1] = ft;
            st = HB_struct(&t.f, fields, 2);
            b = HB_body(&t.f, "root_overlap");
            x = HB_local(&t.f, b, st, "x", LF_VAR);
            y = HB_local(&t.f, b, ft, "y", LF_VAR);
            r = HB_local(&t.f, b, ft, "r", LF_VAR);
            b0 = HB_block(b);
            f0 = HB_field(&t.f, b, HB_place(&t.f, b, x), 0, st);
            l = HB_loan(&t.f, b, lk == 0 ? SB_SHARED : SB_MUT, LV_USER,
                        false, f0);
            /* Access the whole root x while the field x.0 is borrowed. */
            rc = run_action_fx(&t, b, b0, y, r, act,
                               HB_place(&t.f, b, x), &l, 1, &l, 1);
            CHECK_EQ_INT(rc, want);
            fxa_free(&t);
        }
    }
}

/* ---- constant and run-time index places ---- */

static SirPlace idx_const(Hb *f, SirBody *b, SirPlace base, uint32_t k,
                          SirTy src_ty) {
    SirProj pr;

    (void)f;
    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_INDEX;
    pr.idx = k;
    pr.key = SIR_NONE;
    pr.ty = src_ty;
    return sir_place_proj(b, base, pr);
}

static void test_index_places(void) {
    int act;
    AFx t;
    SirTy slice_ty;
    SirBody *b;
    SirLocal a, idx, y, r;
    SirBlock b0;
    SirPlace p0, p1, pd;
    SirLoan l;

    /* Distinct constant indices of one slice are disjoint even for a Mut
     * loan: a[0] and a[1] may be borrowed/written independently. */
    for (act = 0; act < ACT_COUNT; act++) {
        fxa_init(&t);
        slice_ty = HB_slice_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "idx_disjoint");
        a = HB_local(&t.f, b, slice_ty, "a", LF_VAR);
        idx = HB_local(&t.f, b, t.f.t_i32, "idx", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        p0 = idx_const(&t.f, b, HB_place(&t.f, b, a), 0, slice_ty);
        p1 = idx_const(&t.f, b, HB_place(&t.f, b, a), 1, slice_ty);
        l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, p0);
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, act, p1, &l, 1,
                                   &l, 1), 0);
        fxa_free(&t);
    }

    /* A run-time index [*] overlaps every constant index. */
    for (act = 0; act < ACT_COUNT; act++) {
        int want = act == ACT_READ || act == ACT_SHARED ? 0 : 1;

        fxa_init(&t);
        slice_ty = HB_slice_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "idx_runtime");
        a = HB_local(&t.f, b, slice_ty, "a", LF_VAR);
        idx = HB_local(&t.f, b, t.f.t_i32, "idx", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        p0 = idx_const(&t.f, b, HB_place(&t.f, b, a), 0, slice_ty);
        pd = HB_index(&t.f, b, HB_place(&t.f, b, a), idx, slice_ty);
        l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false, p0);
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, act, pd, &l, 1,
                                   &l, 1), want);
        fxa_free(&t);
    }

    /* A loan on the whole container overlaps a constant element place. */
    for (act = 0; act < ACT_COUNT; act++) {
        int want = act == ACT_READ || act == ACT_SHARED ? 0 : 1;

        fxa_init(&t);
        slice_ty = HB_slice_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "idx_prefix");
        a = HB_local(&t.f, b, slice_ty, "a", LF_VAR);
        idx = HB_local(&t.f, b, t.f.t_i32, "idx", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        p1 = idx_const(&t.f, b, HB_place(&t.f, b, a), 1, slice_ty);
        l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                    HB_place(&t.f, b, a));
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, act, p1, &l, 1,
                                   &l, 1), want);
        fxa_free(&t);
    }
}

/* ---- reborrows through a mut view ---- */

static void test_reborrow(void) {
    static const int shared_ok[ACT_COUNT] = {
        /* READ */ 0, /* SHARED */ 0, /* WRITE */ 1, /* MUT */ 1,
        /* MOVE */ 1, /* FREE */ 1, /* DROP */ 1
    };
    int act;

    /* Shared reborrow loan on *m: reads of *m (and of m) are allowed; writes,
     * exclusive borrows, moves and drops conflict. */
    for (act = 0; act < ACT_COUNT; act++) {
        AFx t;
        SirBody *b;
        SirTy mut_ty;
        SirLocal m, y, r;
        SirBlock b0;
        SirPlace dm;
        SirLoan l;

        fxa_init(&t);
        mut_ty = HB_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "reborrow_shared");
        m = HB_local(&t.f, b, mut_ty, "m", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        dm = HB_deref(&t.f, b, HB_place(&t.f, b, m), mut_ty);
        l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false, dm);
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, act, dm, &l, 1,
                                   &l, 1), shared_ok[act]);
        fxa_free(&t);
    }

    /* Reading the view m itself is allowed while *m has a Shared loan;
     * writing or moving m conflicts. */
    {
        static const int acts[3] = { ACT_READ, ACT_WRITE, ACT_MOVE };
        static const int wants[3] = { 0, 1, 1 };
        int k;

        for (k = 0; k < 3; k++) {
            AFx t;
            SirBody *b;
            SirTy mut_ty;
            SirLocal m, y, r;
            SirBlock b0;
            SirPlace dm;
            SirLoan l;

            fxa_init(&t);
            mut_ty = HB_mut(&t.f, t.f.t_i32);
            b = HB_body(&t.f, "reborrow_read_m");
            m = HB_local(&t.f, b, mut_ty, "m", LF_VAR);
            y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
            r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
            b0 = HB_block(b);
            dm = HB_deref(&t.f, b, HB_place(&t.f, b, m), mut_ty);
            l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false, dm);
            CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, acts[k],
                                       HB_place(&t.f, b, m), &l, 1, &l, 1),
                         wants[k]);
            fxa_free(&t);
        }
    }

    /* Exclusive reborrow loan on *m freezes m: every access to *m or m
     * conflicts while it lives. */
    for (act = 0; act < ACT_COUNT; act++) {
        AFx t;
        SirBody *b;
        SirTy mut_ty;
        SirLocal m, y, r;
        SirBlock b0;
        SirPlace dm;
        SirLoan l;

        fxa_init(&t);
        mut_ty = HB_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "reborrow_mut");
        m = HB_local(&t.f, b, mut_ty, "m", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        dm = HB_deref(&t.f, b, HB_place(&t.f, b, m), mut_ty);
        l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, dm);
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, act, dm, &l, 1,
                                   &l, 1), 1);
        fxa_free(&t);
    }
    {
        AFx t;
        SirBody *b;
        SirTy mut_ty;
        SirLocal m, y, r;
        SirBlock b0;
        SirPlace dm;
        SirLoan l;

        fxa_init(&t);
        mut_ty = HB_mut(&t.f, t.f.t_i32);
        b = HB_body(&t.f, "reborrow_mut_read_m");
        m = HB_local(&t.f, b, mut_ty, "m", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
        b0 = HB_block(b);
        dm = HB_deref(&t.f, b, HB_place(&t.f, b, m), mut_ty);
        l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, dm);
        CHECK_EQ_INT(run_action_fx(&t, b, b0, y, r, ACT_READ,
                                   HB_place(&t.f, b, m), &l, 1, &l, 1), 1);
        fxa_free(&t);
    }
}

/* A reborrow of `*m` through a mut view adds a loan on *m with `b <= a`
 * (spec/borrow-checker.md §10.4): cons_assign emits `a: rl` from the view's
 * lifetime a to the fresh loan region rl, and `rl: dst_slot0`. */
static bool has_cons(const RegionCx *rcx, RVar longer, RVar shorter,
                     RegReason reason) {
    size_t i;

    for (i = 0; i < rcx->cons.n; i++) {
        const Outlives *c = &rcx->cons.v[i];

        if (c->longer == longer && c->shorter == shorter &&
            c->reason == (uint8_t)reason)
            return true;
    }
    return false;
}

static void test_reborrow_region_constraint(void) {
    AFx t;
    SirBody *b;
    SirTy mut_ty, ref_ty;
    SirSlot mslot;
    SirLocal m, r;
    SirBlock b0;
    SirPlace dm;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    SirSig *sig;
    Sym names[1];
    RegionCx rcx;
    LoanFlow lf;
    RVar rl, rslot;

    fxa_init(&t);
    mut_ty = HB_mut(&t.f, t.f.t_i32);
    mslot = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, 0);
    HB_set_slots(&t.f, mut_ty, &mslot, 1, NULL);
    ref_ty = HB_ty_named(&t.f, STK_REF, "ref_el");
    {
        SirSlot rsl = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);

        HB_set_slots(&t.f, ref_ty, &rsl, 1, NULL);
    }
    b = HB_body(&t.f, "reborrow_cons");
    sig = HB_sig(&t.f, NULL);
    memset(sig, 0, sizeof *sig);
    names[0] = HB_sym(&t.f, "a");
    sig->nlife = 1;
    {
        Sym *ln = arena_alloc(t.f.a, sizeof *ln);

        ln[0] = names[0];
        sig->life_name = ln;
    }
    b->sig = sig;
    m = HB_local(&t.f, b, mut_ty, "m", LF_ARG);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    dm = HB_deref(&t.f, b, HB_place(&t.f, b, m), mut_ty);
    l = HB_loan(&t.f, b, SB_SHARED, LV_USER, false, dm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_SHARED, dm, l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);

    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&t.cx, b, &rcx, &lf), 0);
    rl = rcx.nvars - 1u;                 /* the single fresh loan region */
    rslot = regions_slot_var(&rcx, r, 0);
    CHECK(rslot != SIR_NONE);
    CHECK(rl > rslot);                   /* appended after the allocated vars */
    CHECK(has_cons(&rcx, 1, rl, RS_ASSIGN));       /* view lifetime a: rl */
    CHECK(has_cons(&rcx, rl, rslot, RS_ASSIGN));   /* rl: destination slot 0 */
    fxa_free(&t);
}

int main(void) {
    test_matrix_full();
    test_field_overlap_and_disjoint();
    test_index_places();
    test_reborrow();
    test_reborrow_region_constraint();
    TEST_MAIN_END();
}
