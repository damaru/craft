/* Unit tests for the SIR dump and structural verifier (src/sir/dump.c,
 * src/sir/verify.c): the exact `--dump-sir` format of docs/sir.md for a
 * body with locals, globals, loans, defers, closures, statements, rvalues,
 * terminators and origins; the remaining rvalue/terminator/drop/flavor
 * spellings; and `sir_verify` accepting good bodies while rejecting
 * malformed ones (unterminated blocks, out-of-range targets and locals,
 * bad operand shapes, broken storage nesting, undefined/duplicate loans,
 * diverging-call targets, bad points, entries and flags). */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "ct/value.h"

/* dump.c owns this record (sir.h only forward-declares it): the fields are
   the three named in sir.h's comment -- site, block and a BX_* edge mask. */
struct SirDeferInfo {
    Pos site;
    SirBlock block;
    uint8_t edges;
};

static char *capture_dump(const SirBody *b) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    if (!f)
        return NULL;
    sir_dump(f, b);
    fclose(f);
    return buf;
}

static void expect_dump(const SirBody *b, const char *want) {
    char *got = capture_dump(b);

    CHECK(got != NULL);
    if (!got)
        return;
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "--- dump mismatch: want ---\n%s--- got ---\n%s---\n", want, got);
        sc_fails++;
    }
    free(got);
}

static void expect_has(const char *hay, const char *needle, const char *what) {
    if (!hay || !strstr(hay, needle)) {
        fprintf(stderr, "dump missing %s: want substring [%s]\n", what, needle);
        sc_fails++;
    }
}

static CtVal cv_int(int64_t v, bool sgn) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_INT;
    c.sgn = sgn;
    c.as.i = v;
    return c;
}

static CtVal cv_bool(bool v) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_BOOL;
    c.as.b = v;
    return c;
}

static CtVal cv_char(uint32_t ch) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_CHAR;
    c.as.ch = ch;
    return c;
}

static CtVal cv_str(const char *s) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_STR;
    c.as.s.p = s;
    c.as.s.n = s ? strlen(s) : 0;
    return c;
}

static CtVal cv_enum(uint32_t variant) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_ENUM;
    c.as.agg.variant = variant;
    return c;
}

static CtVal cv_void(void) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_VOID;
    return c;
}

static CtVal cv_array(const CtVal *v, size_t n) {
    CtVal c;

    memset(&c, 0, sizeof c);
    c.k = CV_ARRAY;
    c.as.arr.v = v;
    c.as.arr.n = n;
    return c;
}

static SirOperand op_const_with(SirTy ty, const CtVal *v) {
    SirOperand o = HB_op_const(ty);

    o.k = v;
    return o;
}

static SirStmt set_org(SirStmt s, FileId file, uint32_t off, HirId hir) {
    s.org.pos.file = file;
    s.org.pos.off = off;
    s.org.hir = hir;
    return s;
}

static SirTerm set_term_org(SirTerm t, FileId file, uint32_t off, HirId hir) {
    t.org.pos.file = file;
    t.org.pos.off = off;
    t.org.hir = hir;
    return t;
}

/* A minimal child closure body used by the dump tests. */
static SirBody *make_child(Hb *f, const char *name, uint32_t decl, FileId file,
                           uint32_t off, HirId ret_hir) {
    SirBody *c = sir_body_new(f->a, HB_sym(f, name), decl, (Pos){ file, off }, f->tv);
    SirLocal l0 = HB_local(f, c, f->t_i32, 0, LF_RET);
    SirBlock b0 = HB_block(c);
    SirTerm t = HB_return(f);

    c->flags = BODY_CLOSURE;
    c->entry = b0;
    (void)l0;
    t = set_term_org(t, file, 1, ret_hir);
    sir_set_term(c, b0, t);
    (void)sir_number(c);
    return c;
}

/* ---- exact dump of the main fixture body ------------------------------ */

static void test_dump_main(void) {
    Hb f;
    SirBody *b, *child, **closures;
    SirTy own_ty, mut_ty, gc_ty, ref_ty, params[2];
    SirLocal l0, l1, l2, l3, l4, l5, l6;
    SirBlock b0, b1;
    SirGlobal *globs;
    SirLoan l0id, l1id, l2id;
    struct SirDeferInfo *defs;
    SirStmt s;
    SirTerm t;
    SirCallee cal;
    SirOperand o, args[1];
    SirLoan acts[1];
    CtVal ci42, cbt;
    uint32_t i;

    HB_init(&f);
    f.at.file = 1;
    f.at.off = 10;

    own_ty = HB_ty_named(&f, STK_OWN, "own");
    HB_tyof(own_ty)->needs_drop = true;
    mut_ty = HB_ty_named(&f, STK_MUT, "mut");
    gc_ty = HB_ty_named(&f, STK_GC, "gc");
    ref_ty = HB_ty_named(&f, STK_REF, "ref");

    b = sir_body_new(f.a, HB_sym(&f, "demo"), 7, (Pos){ 1, 10 }, f.tv);
    b->flags = BODY_UNSAFE_FN | BODY_GENERIC;
    params[0] = f.t_i32;
    params[1] = f.t_i32;
    {
        SirSig *sig = HB_sig_params(&f, params, 2, f.t_i32);

        sig->recv = 2;              /* ref */
        sig->is_unsafe = true;
        b->sig = sig;
    }

    l0 = HB_local(&f, b, f.t_i32, 0, LF_RET);
    l1 = HB_local(&f, b, f.t_i32, "a", (uint16_t)(LF_ARG | LF_COPY));
    l2 = HB_local(&f, b, own_ty, "x", (uint16_t)(LF_ARG | LF_OWNER | LF_NEEDS_DROP));
    l3 = HB_local(&f, b, mut_ty, "m", (uint16_t)(LF_ARG | LF_EXCL_VIEW));
    l4 = HB_local(&f, b, gc_ty, "g", (uint16_t)(LF_TEMP | LF_COPY | LF_GC_CARRYING));
    l5 = HB_local(&f, b, ref_ty, "r", (uint16_t)(LF_VAR | LF_COPY));
    l6 = HB_local(&f, b, f.t_bool, "flag", (uint16_t)(LF_VAR | LF_UPVAR));
    b->nargs = 3;
    (void)l3; (void)l4; (void)l6;

    globs = arena_alloc(f.a, 2 * sizeof *globs);
    memset(globs, 0, 2 * sizeof *globs);
    globs[0].name = HB_sym(&f, "G");
    globs[0].ty = f.t_i32;
    globs[0].is_var = 1;
    globs[0].pos = (Pos){ 1, 20 };
    globs[1].name = HB_sym(&f, "C");
    globs[1].ty = own_ty;
    globs[1].is_var = 0;
    globs[1].pos = (Pos){ 1, 30 };
    b->nglobals = 2;
    b->globals = globs;

    l0id = HB_loan(&f, b, SB_SHARED, LV_USER, false, HB_place(&f, b, l2));
    b->loans[l0id].org = HB_org_at(&f, 5);
    b->loans[l0id].org.pos = (Pos){ 1, 40 };
    l1id = HB_loan(&f, b, SB_MUT_2PHASE, LV_RECV, true, HB_place(&f, b, l2));
    b->loans[l1id].org = HB_org_at(&f, 6);
    b->loans[l1id].org.pos = (Pos){ 1, 41 };
    b->loans[l1id].reserve = 2;
    b->loans[l1id].activate = 16;
    l2id = HB_loan(&f, b, SB_MUT, LV_CAPTURE, false, HB_place(&f, b, l5));
    b->loans[l2id].org = HB_org_at(&f, 7);
    b->loans[l2id].org.pos = (Pos){ 1, 42 };

    defs = arena_alloc(f.a, 2 * sizeof *defs);
    memset(defs, 0, 2 * sizeof *defs);
    defs[0].site = (Pos){ 1, 50 };
    defs[0].block = 0;
    defs[0].edges = (uint8_t)((1u << 0) | (1u << 3));   /* fall, return */
    defs[1].site = (Pos){ 1, 51 };
    defs[1].block = 1;
    defs[1].edges = 0;
    b->ndefers = 2;
    b->defers = defs;

    child = make_child(&f, "inner", 8, 1, 10, 3);
    closures = arena_alloc(f.a, sizeof *closures);
    closures[0] = child;
    b->nclosures = 1;
    b->closures = closures;

    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    b->blocks[b0].flags = (uint8_t)(BF_LOOP_HEADER | BF_INSERTED);

    /* B0: storage-live, REF, binary with a constant, drop [unsafe] with a
       defer/edge origin, defer-arm, unsafe markers, switch. */
    s = HB_st_storage(&f, l2, true, 0);
    s = set_org(s, 1, 100, 20);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&f, HB_place(&f, b, l2),
                     HB_rv_ref(&f, own_ty, SB_SHARED, HB_place(&f, b, l2), l0id), 0);
    s = set_org(s, 1, 101, 21);
    HB_stmt(b, b0, s);
    ci42 = cv_int(42, true);
    o = op_const_with(f.t_i32, &ci42);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_binary(&f, f.t_i32, 3, HB_op_copy(&f, b, l1), o), 0));
    s = HB_st_drop(&f, HB_place(&f, b, l2), DROP_SCOPE, SF_UNSAFE);
    s = set_org(s, 1, 103, 23);
    s.org.defer = 2;
    s.org.edge = 4;
    HB_stmt(b, b0, s);
    HB_stmt(b, b0, HB_st_defer_arm(&f, 7, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, true, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, false, 0));
    {
        SirCase cs[1];

        cs[0].value = 0;
        cs[0].target = b1;
        t = HB_switch(&f, HB_op_copy(&f, b, l6), cs, 1, b1, SW_IF, 11, 12, 4);
        HB_term(b, b0, t);
    }

    /* B1: REFs, use, cast, free, consume, storage-dead, const, call. */
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, l5),
                                HB_rv_ref(&f, ref_ty, SB_MUT_2PHASE,
                                          HB_place(&f, b, l2), l1id), 0));
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, l5),
                                HB_rv_ref(&f, ref_ty, SB_MUT,
                                          HB_place(&f, b, l5), l2id), 0));
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_use(&f, f.t_i32, HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, l4),
                                HB_rv_cast(&f, f.t_i32, SCK_BORROW_TO_RAW,
                                           HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b1, HB_st_free(&f, HB_place(&f, b, l2), 0));
    HB_stmt(b, b1, HB_st_consume(&f, HB_place(&f, b, l3), 0));
    HB_stmt(b, b1, HB_st_storage(&f, l2, false, 0));
    cbt = cv_bool(true);
    o = op_const_with(f.t_bool, &cbt);
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, l0),
                                HB_rv_use(&f, f.t_bool, o), 0));

    memset(&cal, 0, sizeof cal);
    cal.kind = CL_FN;
    cal.decl = 21;
    cal.ntargs = 1;
    {
        SirTy *ta = arena_alloc(f.a, sizeof *ta);

        ta[0] = f.t_i32;
        cal.targs = ta;
    }
    cal.is_unsafe = 1;
    args[0] = HB_op_copy(&f, b, l1);
    acts[0] = l1id;
    t = HB_call(&f, cal, args, 1, HB_place(&f, b, l0), b0, acts, 1);
    HB_term(b, b1, t);

    (void)sir_number(b);
    CHECK_EQ_INT(b->npoints, 17);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);

    expect_dump(b,
        "fn demo decl=7 at=1:10 entry=B0 locals=7 args=3 blocks=2 points=17 flags=unsafe-fn,generic\n"
        "  sig recv=ref params=(i32, i32) ret=i32 diverges=0 unsafe=1\n"
        "  local _0 - : i32 flags=ret\n"
        "  local _1 a : i32 flags=arg,copy\n"
        "  local _2 x : own flags=arg,owner,needs-drop\n"
        "  local _3 m : mut flags=arg,excl-view\n"
        "  local _4 g : gc flags=temp,copy,gc-carrying\n"
        "  local _5 r : ref flags=var,copy\n"
        "  local _6 flag : bool flags=var,upvar\n"
        "  global g0 G : i32 var decl=4294967295 at=1:20\n"
        "  global g1 C : own const decl=4294967295 at=1:30\n"
        "  loan l0 shared flavor=user place=_2 reserve=- activate=- @1:40#5\n"
        "  loan l1 mut-2phase flavor=recv place=_2 reserve=P2 activate=P16 @1:41#6\n"
        "  loan l2 mut flavor=capture place=_5 reserve=- activate=- @1:42#7\n"
        "  defer d0 at=1:50 block=B0 edges=fall,return\n"
        "  defer d1 at=1:51 block=B1 edges=-\n"
        "  closure c0 inner\n"
        "  block B0 first=P0 loop-header inserted\n"
        "    P0: storage-live _2 @1:100#20\n"
        "    P1: assign _2 = ref shared _2 loan=l0 @1:101#21\n"
        "    P2: assign _1 = binary op=3 copy _1, const 42 @1:10#4294967295\n"
        "    P3: drop scope _2 [unsafe] @1:103#23^d2/e4\n"
        "    P4: defer-arm 7 @1:10#4294967295\n"
        "    P5: unsafe-begin @1:10#4294967295\n"
        "    P6: unsafe-end @1:10#4294967295\n"
        "    P7: switch copy _6 origin=if cond=11 whole=12 loop=4 cases=(0 -> B1) else B1 @1:10#4294967295\n"
        "  block B1 first=P8\n"
        "    P8: assign _5 = ref mut-2phase _2 loan=l1 @1:10#4294967295\n"
        "    P9: assign _5 = ref mut _5 loan=l2 @1:10#4294967295\n"
        "    P10: assign _1 = use copy _1 @1:10#4294967295\n"
        "    P11: assign _4 = cast borrow-to-raw copy _1 @1:10#4294967295\n"
        "    P12: free _2 @1:10#4294967295\n"
        "    P13: consume _3 @1:10#4294967295\n"
        "    P14: storage-dead _2 @1:10#4294967295\n"
        "    P15: assign _0 = use const true @1:10#4294967295\n"
        "    P16: call fn decl=21 targs=(i32) unsafe args=(copy _1) dest=_0 target=B0 activate=(l1) @1:10#4294967295\n"
        "end\n"
        "fn inner decl=8 at=1:10 entry=B0 locals=1 args=0 blocks=1 points=1 flags=closure\n"
        "  sig recv=none params=() ret=- diverges=0 unsafe=0\n"
        "  local _0 - : i32 flags=ret\n"
        "  block B0 first=P0\n"
        "    P0: return @1:1#3\n"
        "end\n");

    /* Two dumps of the same body are byte-identical. */
    {
        char *a = capture_dump(b);
        char *c = capture_dump(b);

        CHECK(a && c);
        if (a && c)
            CHECK_EQ_STR(a, c);
        free(a);
        free(c);
    }

    /* A body with no flags, no signature and an empty name prints "-". */
    {
        SirBody *e = HB_body(&f, NULL);
        SirBlock eb = HB_block(e);

        e->entry = eb;
        HB_term(e, eb, HB_return(&f));
        (void)sir_number(e);
        expect_dump(e,
            "fn - decl=4294967295 at=1:10 entry=B0 locals=0 args=0 blocks=1 points=1 flags=-\n"
            "  sig recv=none params=() ret=- diverges=0 unsafe=0\n"
            "  block B0 first=P0\n"
            "    P0: return @1:10#4294967295\n"
            "end\n");
    }

    (void)i;
    HB_free(&f);
}

/* ---- remaining rvalue, statement, place and metadata spellings -------- */

static void test_dump_fragments(void) {
    Hb f;
    SirBody *b, *kid, **closures;
    SirLocal l0, l1, l2;
    SirBlock b0;
    struct SirDeferInfo *defs;
    SirPlace p;
    SirOperand ops[3];
    CtVal c1, c2, c7, cneg, cbool, cchar, cstr, carr, cenum, cvoid, carrvals[2];
    char *d;
    uint32_t i;

    HB_init(&f);
    b = HB_body(&f, "ops");
    b->flags = BODY_UNSAFE_FN | BODY_DIVERGES | BODY_GENERIC | BODY_CLOSURE;
    {
        SirSig *sig = HB_sig(&f, f.t_str);

        sig->recv = 4;              /* own */
        sig->diverges = true;
        b->sig = sig;
    }

    l0 = HB_local(&f, b, f.t_i32, 0, LF_RET);
    l1 = HB_local(&f, b, f.t_i32, "all",
                  (uint16_t)(LF_ARG | LF_RET | LF_VAR | LF_TEMP | LF_OWNER |
                             LF_NEEDS_DROP | LF_COPY | LF_EXCL_VIEW |
                             LF_GC_CARRYING | LF_UPVAR));
    l2 = HB_local(&f, b, f.t_i32, "x", (uint16_t)LF_VAR);
    b->nargs = 1;

    /* Every loan flavor word, plus reserve/activate points. */
    for (i = 0; i < 9; i++) {
        SirLoanInfo li;
        uint8_t kind = (uint8_t)(i % 3);

        memset(&li, 0, sizeof li);
        li.kind = kind;
        li.flavor = (uint8_t)i;
        li.two_phase = kind == SB_MUT_2PHASE ? 1 : 0;
        li.place = HB_place(&f, b, l1);
        li.org = HB_org(&f);
        li.org.hir = i;
        (void)sir_new_loan(b, li);
    }
    b->loans[8].reserve = 3;
    b->loans[8].activate = 4;

    /* Defer edge words and an unknown edge bit. */
    defs = arena_alloc(f.a, 2 * sizeof *defs);
    memset(defs, 0, 2 * sizeof *defs);
    defs[0].site = (Pos){ 0, 0 };
    defs[0].block = 0;
    defs[0].edges = (uint8_t)((1u << 0) | (1u << 1) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5));
    defs[1].site = (Pos){ 0, 0 };
    defs[1].block = 0;
    defs[1].edges = 128;
    b->ndefers = 2;
    b->defers = defs;

    kid = make_child(&f, "kid", 9, 0, 0, 0);
    closures = arena_alloc(f.a, sizeof *closures);
    closures[0] = kid;
    b->nclosures = 1;
    b->closures = closures;

    b0 = HB_block(b);
    b->entry = b0;

    /* Rvalue spellings. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_unary(&f, f.t_i32, 4, HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_cast(&f, f.t_i32, SCK_NUMERIC, HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_cast(&f, f.t_i32, SCK_RAW_TO_BORROW, HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_cast(&f, f.t_i32, SCK_DYN, HB_op_copy(&f, b, l1)), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_cast(&f, f.t_i32, SCK_OTHER, HB_op_copy(&f, b, l1)), 0));
    c1 = cv_int(1, true);
    c2 = cv_int(2, true);
    ops[0] = op_const_with(f.t_i32, &c1);
    ops[1] = op_const_with(f.t_i32, &c2);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_agg(&f, f.t_i32, SAG_STRUCT, ops, 2), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_agg(&f, f.t_i32, SAG_TUPLE, ops, 1), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_agg(&f, f.t_i32, SAG_ARRAY, NULL, 0), 0));
    ops[0] = HB_op_copy(&f, b, l1);
    ops[1] = HB_op_move(&f, b, l2);
    ops[1].flags = (uint8_t)(SOF_DESTRUCT | SOF_REBORROW);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_agg(&f, f.t_i32, SAG_VARIANT, ops, 2), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_box(&f, f.t_i32, HB_op_copy(&f, b, l1), true), 0));
    p = HB_place(&f, b, l2);
    p = HB_field(&f, b, p, 0, f.t_i32);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_len(&f, f.t_i32, p), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_discr(&f, f.t_i32, p), 0));

    /* Constant literal spellings. */
    cneg = cv_int(-5, true);
    ops[0] = op_const_with(f.t_i32, &cneg);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));
    c7 = cv_int(7, false);
    ops[0] = op_const_with(f.t_i32, &c7);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));
    cbool = cv_bool(false);
    ops[0] = op_const_with(f.t_bool, &cbool);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_bool, ops[0]), 0));
    cchar = cv_char('\n');
    ops[0] = op_const_with(f.t_char, &cchar);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_char, ops[0]), 0));
    cstr = cv_str("hi\n");
    ops[0] = op_const_with(f.t_str, &cstr);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_str, ops[0]), 0));
    carrvals[0] = cv_int(1, true);
    carrvals[1] = cv_int(2, true);
    carr = cv_array(carrvals, 2);
    ops[0] = op_const_with(f.t_i32, &carr);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));
    cenum = cv_enum(2);
    ops[0] = op_const_with(f.t_i32, &cenum);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));
    cvoid = cv_void();
    ops[0] = op_const_with(f.t_void, &cvoid);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_void, ops[0]), 0));
    ops[0] = HB_op_const(f.t_i32);              /* const with a NULL value */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));

    /* Place projections: field, run-time index local, deref, downcast. */
    p = HB_place(&f, b, l1);
    p = HB_field(&f, b, p, 0, f.t_i32);
    p = HB_index(&f, b, p, l1, f.t_i32);
    p = HB_deref(&f, b, p, f.t_i32);
    p = HB_downcast(&f, b, p, 2, f.t_i32);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_use(&f, f.t_i32, HB_op_place(p, f.t_i32, SO_COPY)), 0));

    /* Drop kinds, free/consume, defer-arm, unsafe markers, storage. */
    HB_stmt(b, b0, HB_st_drop(&f, HB_place(&f, b, l1), DROP_TEMP, 0));
    HB_stmt(b, b0, HB_st_drop(&f, HB_place(&f, b, l1), DROP_OVERWRITE, 0));
    HB_stmt(b, b0, HB_st_drop(&f, HB_place(&f, b, l1), DROP_EXPLICIT, 0));
    HB_stmt(b, b0, HB_st_drop(&f, HB_place(&f, b, l1), DROP_INSERTED, 0));
    HB_stmt(b, b0, HB_st_drop(&f, HB_place(&f, b, l1), DROP_UNBOUND, 0));
    HB_stmt(b, b0, HB_st_free(&f, HB_place(&f, b, l1), 0));
    HB_stmt(b, b0, HB_st_consume(&f, HB_place(&f, b, l1), 0));
    HB_stmt(b, b0, HB_st_defer_arm(&f, 3, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, true, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, false, 0));
    HB_stmt(b, b0, HB_st_storage(&f, l1, true, 0));
    HB_stmt(b, b0, HB_st_storage(&f, l1, false, 0));

    /* Move operand flags and a closure rvalue. */
    ops[0] = HB_op_move(&f, b, l2);
    ops[0].flags = (uint8_t)(SOF_DESTRUCT | SOF_REBORROW);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1), HB_rv_use(&f, f.t_i32, ops[0]), 0));
    ops[0] = HB_op_copy(&f, b, l1);
    ops[1] = HB_op_move(&f, b, l2);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, l1),
                                HB_rv_closure(&f, f.t_i32, 0, ops, 2), 0));

    HB_term(b, b0, HB_return(&f));
    (void)sir_number(b);

    d = capture_dump(b);
    CHECK(d != NULL);
    if (!d) {
        HB_free(&f);
        return;
    }

    expect_has(d, "fn ops decl=4294967295 at=0:0 entry=B0 locals=3 args=1 blocks=1 points=", "body header");
    expect_has(d, "flags=unsafe-fn,diverges,generic,closure\n", "all body flags");
    expect_has(d, "  sig recv=own params=() ret=str diverges=1 unsafe=0\n", "signature line");
    expect_has(d, "  local _1 all : i32 flags=arg,ret,var,temp,owner,needs-drop,copy,excl-view,gc-carrying,upvar\n", "all local flags");
    expect_has(d, "  loan l0 shared flavor=user place=_1 reserve=- activate=- @0:0#0\n", "loan flavor user");
    expect_has(d, "  loan l1 mut flavor=recv place=_1 reserve=- activate=- @0:0#1\n", "loan flavor recv");
    expect_has(d, "  loan l2 mut-2phase flavor=index place=_1 reserve=- activate=- @0:0#2\n", "loan flavor index");
    expect_has(d, "  loan l3 shared flavor=arg-reborrow place=_1 reserve=- activate=- @0:0#3\n", "loan flavor arg-reborrow");
    expect_has(d, "  loan l4 mut flavor=deref-call place=_1 reserve=- activate=- @0:0#4\n", "loan flavor deref-call");
    expect_has(d, "  loan l5 mut-2phase flavor=capture place=_1 reserve=- activate=- @0:0#5\n", "loan flavor capture");
    expect_has(d, "  loan l6 shared flavor=task-capture place=_1 reserve=- activate=- @0:0#6\n", "loan flavor task-capture");
    expect_has(d, "  loan l7 mut flavor=guard place=_1 reserve=- activate=- @0:0#7\n", "loan flavor guard");
    expect_has(d, "  loan l8 mut-2phase flavor=temp-borrow place=_1 reserve=P3 activate=P4 @0:0#8\n", "loan flavor temp-borrow and points");
    expect_has(d, "  defer d0 at=0:0 block=B0 edges=fall,break,continue,return,try,goto\n", "all defer edges");
    expect_has(d, "  defer d1 at=0:0 block=B0 edges=128\n", "unknown defer edge bits");
    expect_has(d, "  closure c0 kid\n", "closure list");
    expect_has(d, "    P0: assign _1 = unary op=4 copy _1 @0:0#4294967295\n", "unary");
    expect_has(d, "    P1: assign _1 = cast numeric copy _1 @0:0#4294967295\n", "cast numeric");
    expect_has(d, "    P2: assign _1 = cast raw-to-borrow copy _1 @0:0#4294967295\n", "cast raw-to-borrow");
    expect_has(d, "    P3: assign _1 = cast dyn copy _1 @0:0#4294967295\n", "cast dyn");
    expect_has(d, "    P4: assign _1 = cast other copy _1 @0:0#4294967295\n", "cast other");
    expect_has(d, "    P5: assign _1 = agg struct i32 (const 1, const 2) @0:0#4294967295\n", "agg struct");
    expect_has(d, "    P6: assign _1 = agg tuple i32 (const 1) @0:0#4294967295\n", "agg tuple");
    expect_has(d, "    P7: assign _1 = agg array i32 () @0:0#4294967295\n", "agg array");
    expect_has(d, "    P8: assign _1 = agg variant i32 (copy _1, move _2 [destruct] [reborrow]) @0:0#4294967295\n", "agg variant and operand flags");
    expect_has(d, "    P9: assign _1 = box op=0 traced=1 copy _1 @0:0#4294967295\n", "box");
    expect_has(d, "    P10: assign _1 = len _2.0 @0:0#4294967295\n", "len");
    expect_has(d, "    P11: assign _1 = discr _2.0 @0:0#4294967295\n", "discr");
    expect_has(d, "    P12: assign _1 = use const -5 @0:0#4294967295\n", "negative const");
    expect_has(d, "    P13: assign _1 = use const 7 @0:0#4294967295\n", "unsigned const");
    expect_has(d, "    P14: assign _1 = use const false @0:0#4294967295\n", "bool const");
    expect_has(d, "    P15: assign _1 = use const '\\n' @0:0#4294967295\n", "char const escape");
    expect_has(d, "    P16: assign _1 = use const \"hi\\n\" @0:0#4294967295\n", "string const escape");
    expect_has(d, "    P17: assign _1 = use const [1, 2] @0:0#4294967295\n", "array const");
    expect_has(d, "    P18: assign _1 = use const enum#2 @0:0#4294967295\n", "enum const");
    expect_has(d, "    P19: assign _1 = use const void @0:0#4294967295\n", "void const");
    expect_has(d, "    P20: assign _1 = use const - @0:0#4294967295\n", "const with no value");
    expect_has(d, "    P21: assign _1 = use copy _1.0[_1].*#v2 @0:0#4294967295\n", "place projections");
    expect_has(d, "    P22: drop temp _1 @0:0#4294967295\n", "drop temp");
    expect_has(d, "    P23: drop overwrite _1 @0:0#4294967295\n", "drop overwrite");
    expect_has(d, "    P24: drop explicit _1 @0:0#4294967295\n", "drop explicit");
    expect_has(d, "    P25: drop inserted _1 @0:0#4294967295\n", "drop inserted");
    expect_has(d, "    P26: drop unbound _1 @0:0#4294967295\n", "drop unbound");
    expect_has(d, "    P27: free _1 @0:0#4294967295\n", "free");
    expect_has(d, "    P28: consume _1 @0:0#4294967295\n", "consume");
    expect_has(d, "    P29: defer-arm 3 @0:0#4294967295\n", "defer-arm");
    expect_has(d, "    P30: unsafe-begin @0:0#4294967295\n", "unsafe-begin");
    expect_has(d, "    P31: unsafe-end @0:0#4294967295\n", "unsafe-end");
    expect_has(d, "    P32: storage-live _1 @0:0#4294967295\n", "storage-live");
    expect_has(d, "    P33: storage-dead _1 @0:0#4294967295\n", "storage-dead");
    expect_has(d, "    P34: assign _1 = use move _2 [destruct] [reborrow] @0:0#4294967295\n", "move flags");
    expect_has(d, "    P35: assign _1 = closure c0 (copy _1, move _2) @0:0#4294967295\n", "closure rvalue");
    expect_has(d, "    P36: return @0:0#4294967295\n", "return terminator");
    expect_has(d, "fn kid decl=9 at=0:0 entry=B0 locals=1 args=0 blocks=1 points=1 flags=closure\n", "recursive closure dump");
    free(d);

    (void)l0;
    HB_free(&f);
}

/* ---- terminator spellings --------------------------------------------- */

static void expect_switch_origin(SwitchOrigin o, const char *word) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1;
    SirCase cs[1];
    char *d, want[128];

    HB_init(&f);
    b = HB_body(&f, "sw");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    cs[0].value = 1;
    cs[0].target = b1;
    HB_term(b, b0, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b1, o, 0, 0, SIR_NONE));
    HB_term(b, b1, HB_return(&f));
    (void)sir_number(b);
    d = capture_dump(b);
    snprintf(want, sizeof want, "origin=%s cond=0 whole=0 loop=-", word);
    expect_has(d, want, "switch origin");
    free(d);
    HB_free(&f);
}

static void test_dump_terminators(void) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1;
    SirCallee cal;
    SirOperand fnval;
    SirTy targs[2];
    CtVal c5;
    char *d;
    uint32_t k;

    HB_init(&f);
    c5 = cv_int(5, true);

    expect_switch_origin(SW_IF, "if");
    expect_switch_origin(SW_WHILE, "while");
    expect_switch_origin(SW_CFOR, "cfor");
    expect_switch_origin(SW_MATCH, "match");
    expect_switch_origin(SW_FOR_ITER, "for-iter");
    expect_switch_origin(SW_DEFER_ERR, "defer-err");
    expect_switch_origin(SW_OTHER, "other");

    /* Multiple switch cases, negative values, loop id and else none. */
    b = HB_body(&f, "sw2");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    {
        SirCase cs[2];

        cs[0].value = -1;
        cs[0].target = b1;
        cs[1].value = 2;
        cs[1].target = SIR_NONE;
        HB_term(b, b0, HB_switch(&f, HB_op_const(f.t_bool), cs, 2, SIR_NONE, SW_CFOR, 5, 6, 9));
    }
    HB_term(b, b1, HB_return(&f));
    (void)sir_number(b);
    d = capture_dump(b);
    expect_has(d, "switch const - origin=cfor cond=5 whole=6 loop=9 cases=(-1 -> B1, 2 -> none) else none @0:0#4294967295\n", "switch cases");
    free(d);

    /* goto and return. */
    b = HB_body(&f, "goto");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, HB_goto(&f, b1));
    HB_term(b, b1, HB_return(&f));
    (void)sir_number(b);
    d = capture_dump(b);
    expect_has(d, "goto B1 @0:0#4294967295\n", "goto");
    free(d);

    /* Call forms: fn, fn with targs/unsafe/diverges, intrinsic, indirect. */
    b = HB_body(&f, "calls");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    (void)HB_local(&f, b, f.t_i32, "f", LF_VAR);
    targs[0] = f.t_i32;
    targs[1] = f.t_str;
    memset(&cal, 0, sizeof cal);
    cal.kind = CL_FN;
    cal.decl = 4;
    cal.ntargs = 2;
    cal.targs = targs;
    cal.is_unsafe = 1;
    cal.diverges = 1;
    HB_term(b, b0, HB_call(&f, cal, NULL, 0, HB_no_place(), SIR_NONE, NULL, 0));
    memset(&cal, 0, sizeof cal);
    cal.kind = CL_FN;
    cal.decl = 3;
    HB_term(b, b1, HB_call(&f, cal, NULL, 0, HB_no_place(), b0, NULL, 0));
    (void)sir_number(b);
    d = capture_dump(b);
    expect_has(d, "call fn decl=4 targs=(i32, str) unsafe diverges args=() dest=- target=none activate=() @0:0#4294967295\n", "diverging fn call");
    expect_has(d, "call fn decl=3 args=() dest=- target=B0 activate=() @0:0#4294967295\n", "fn call");
    free(d);

    b = HB_body(&f, "icalls");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, HB_intrin_call0(&f, IN_SLEEP, HB_no_place(), b1));
    HB_term(b, b1, HB_intrin_call0(&f, IN_TRAP, HB_no_place(), SIR_NONE));
    (void)sir_number(b);
    d = capture_dump(b);
    expect_has(d, "call intrin sleep args=() dest=- target=B1 activate=() @0:0#4294967295\n", "intrinsic call");
    expect_has(d, "call intrin trap args=() dest=- target=none activate=() @0:0#4294967295\n", "diverging intrinsic call");
    free(d);

    b = HB_body(&f, "indirect");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    (void)HB_local(&f, b, f.t_i32, "fnv", LF_VAR);
    fnval = HB_op_copy(&f, b, 0);
    memset(&cal, 0, sizeof cal);
    cal.kind = CL_INDIRECT;
    cal.decl = SIR_NONE;
    cal.fnval = fnval;
    HB_term(b, b0, HB_call(&f, cal, NULL, 0, HB_no_place(), b1, NULL, 0));
    HB_term(b, b1, HB_return(&f));
    (void)sir_number(b);
    d = capture_dump(b);
    expect_has(d, "call indirect copy _0 args=() dest=- target=B1 activate=() @0:0#4294967295\n", "indirect call");
    free(d);

    /* Trap kinds, including an unknown numeric kind and a message operand. */
    b = HB_body(&f, "traps");
    {
        static const char *const words[14] = {
            "unreachable", "explicit", "bounds", "divzero", "shift", "cast",
            "requires", "key", "overflow", "alloc", "drop", "divoverflow",
            "remzero", "removerflow"
        };

        b->nblocks = 0;                 /* build blocks explicitly below */
        for (k = 0; k < 15; k++) {
            SirBlock blk = HB_block(b);
            SirTerm tm;

            if (k == 0)
                b->entry = blk;
            if (k == 1) {
                SirOperand o = op_const_with(f.t_i32, &c5);

                tm = HB_trap(&f, (uint8_t)k, o);
            } else {
                SirOperand absent;

                memset(&absent, 0, sizeof absent);
                tm = HB_trap(&f, (uint8_t)(k < 15 ? k : 99), absent);
            }
            if (k == 14)
                tm.u.trap.trap_kind = 99;
            sir_set_term(b, blk, tm);
        }
        (void)sir_number(b);
        d = capture_dump(b);
        for (k = 0; k < 14; k++) {
            char want[96];

            snprintf(want, sizeof want, "P%u: trap %s ", (unsigned)k, words[k]);
            expect_has(d, want, "trap kind");
        }
        expect_has(d, "P1: trap explicit const 5 @0:0#4294967295\n", "trap message");
        expect_has(d, "P14: trap trap99 - @0:0#4294967295\n", "unknown trap kind");
        free(d);
    }

    HB_free(&f);
}

/* ---- sir_verify: good bodies ------------------------------------------ */

static SirBody *simple_skeleton(Hb *f, SirLocal *l0, SirLocal *l1, SirBlock *b0) {
    SirBody *b = HB_body(f, "v");

    *l0 = HB_local(f, b, f->t_i32, "ret", LF_RET);
    *l1 = HB_local(f, b, f->t_i32, "a", (uint16_t)(LF_ARG | LF_COPY));
    *b0 = HB_block(b);
    b->entry = *b0;
    return b;
}

static SirBody *good_body(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_stmt(b, b0, HB_st_assign(f, HB_place(f, b, l0),
                                HB_rv_use(f, f->t_i32, HB_op_copy(f, b, l1)), 0));
    HB_term(b, b0, HB_return(f));
    (void)HB_finish(b);
    return b;
}

static void test_verify_good(void) {
    Hb f;
    SirBody *b;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    HB_init(&f);
    b = good_body(&f);
    mem = open_memstream(&buf, &len);
    CHECK(mem != NULL);
    if (mem) {
        CHECK_EQ_INT(sir_verify(b, mem), 0);
        fclose(mem);
        CHECK(buf != NULL && buf[0] == '\0');
        free(buf);
    }
    CHECK_EQ_INT(sir_verify(NULL, NULL), 1);

    /* A body with a loop header, storage live/dead, a two-phase loan
       defined and activated at a call, and a switch is accepted. */
    {
        SirBody *c = HB_body(&f, "loopgood");
        SirLocal l0 = HB_local(&f, c, f.t_i32, "ret", LF_RET);
        SirLocal l1 = HB_local(&f, c, f.t_i32, "a", LF_VAR);
        SirLocal l2 = HB_local(&f, c, f.t_i32, "r", LF_VAR);
        SirBlock b0 = HB_block(c);
        SirBlock b1 = HB_block(c);
        SirBlock b2 = HB_block(c);
        SirBlock b3 = HB_block(c);
        SirLoan l;
        SirLoan act[1];
        SirCase cs[1];

        c->entry = b0;
        HB_stmt(c, b0, HB_st_storage(&f, l1, true, 0));
        HB_stmt(c, b0, HB_st_storage(&f, l2, true, 0));
        HB_term(c, b0, HB_goto(&f, b1));
        l = HB_loan(&f, c, SB_MUT_2PHASE, LV_RECV, true, HB_place(&f, c, l1));
        HB_stmt(c, b1, HB_st_assign(&f, HB_place(&f, c, l2),
                                    HB_rv_ref(&f, f.t_i32, SB_MUT_2PHASE,
                                              HB_place(&f, c, l1), l), 0));
        cs[0].value = 0;
        cs[0].target = b1;
        HB_term(c, b1, HB_switch(&f, HB_op_const(f.t_i32), cs, 1, b2,
                                 SW_WHILE, 3, 3, 1));
        HB_stmt(c, b2, HB_st_storage(&f, l2, false, 0));
        act[0] = l;
        HB_term(c, b2, HB_call(&f, HB_callee_fn(5, NULL), NULL, 0,
                               HB_place(&f, c, l0), b3, act, 1));
        HB_stmt(c, b3, HB_st_storage(&f, l1, false, 0));
        HB_term(c, b3, HB_return(&f));
        (void)sir_number(c);
        CHECK_EQ_INT(sir_verify(c, NULL), 0);
    }

    HB_free(&f);
}

/* ---- sir_verify: malformed bodies ------------------------------------- */

static char *verify_err(const SirBody *b, int *rc) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    if (!f) {
        *rc = -1;
        return NULL;
    }
    *rc = sir_verify(b, f);
    fclose(f);
    return buf;
}

static SirBody *bad_unset_term(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    (void)sir_number(b);
    return b;
}

static SirBody *bad_goto_target(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_term(b, b0, HB_goto(f, 99));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_local_place(Hb *f) {
    SirBody *b = good_body(f);

    b->blocks[0].stmt[0].u.assign.dst = sir_place_local(b, 99);
    return b;
}

static SirBody *bad_rvalue_shape(Hb *f) {
    SirBody *b = good_body(f);

    b->blocks[0].stmt[0].u.assign.rv.kind = (uint8_t)RV_BINARY;
    return b;
}

static SirBody *bad_storage_dead(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_stmt(b, b0, HB_st_storage(f, l1, false, 0));
    HB_term(b, b0, HB_return(f));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_loan_undefined(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    (void)HB_loan(f, b, SB_SHARED, LV_USER, false, HB_place(f, b, l1));
    HB_term(b, b0, HB_return(f));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_loan_twice(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);
    SirLoan l = HB_loan(f, b, SB_SHARED, LV_USER, false, HB_place(f, b, l1));

    HB_stmt(b, b0, HB_st_assign(f, HB_place(f, b, l0),
                                HB_rv_ref(f, f->t_i32, SB_SHARED,
                                          HB_place(f, b, l1), l), 0));
    HB_stmt(b, b0, HB_st_assign(f, HB_place(f, b, l0),
                                HB_rv_ref(f, f->t_i32, SB_SHARED,
                                          HB_place(f, b, l1), l), 0));
    HB_term(b, b0, HB_return(f));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_diverging_succ(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_term(b, b0, HB_intrin_call0(f, IN_TRAP, HB_no_place(), b0));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_nondiv_no_target(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_term(b, b0, HB_intrin_call0(f, IN_SLEEP, HB_no_place(), SIR_NONE));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_switch_else(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_term(b, b0, HB_switch(f, HB_op_const(f->t_i32), NULL, 0, 99,
                             SW_IF, 0, 0, SIR_NONE));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_closure_index(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);

    HB_stmt(b, b0, HB_st_assign(f, HB_place(f, b, l0),
                                HB_rv_closure(f, f->t_i32, 0, NULL, 0), 0));
    HB_term(b, b0, HB_return(f));
    (void)sir_number(b);
    return b;
}

static SirBody *bad_points(Hb *f) {
    SirBody *b = good_body(f);

    b->blocks[0].first = 5;
    return b;
}

static SirBody *bad_entry(Hb *f) {
    SirBody *b = good_body(f);

    b->entry = 9;
    return b;
}

static SirBody *bad_stmt_kind(Hb *f) {
    SirBody *b = good_body(f);

    b->blocks[0].stmt[0].kind = 99;
    return b;
}

static SirBody *bad_local_flags(Hb *f) {
    SirBody *b = good_body(f);

    b->locals[0].flags |= 0x8000;
    return b;
}

static SirBody *bad_loan_activation(Hb *f) {
    SirLocal l0, l1;
    SirBlock b0;
    SirBody *b = simple_skeleton(f, &l0, &l1, &b0);
    SirLoan l = HB_loan(f, b, SB_SHARED, LV_USER, false, HB_place(f, b, l1));
    SirLoan act[1];

    HB_stmt(b, b0, HB_st_assign(f, HB_place(f, b, l0),
                                HB_rv_ref(f, f->t_i32, SB_SHARED,
                                          HB_place(f, b, l1), l), 0));
    act[0] = l;
    HB_term(b, b0, HB_call(f, HB_callee_fn(3, NULL), NULL, 0,
                           HB_no_place(), b0, act, 1));
    (void)sir_number(b);
    return b;
}

static void test_verify_bad(void) {
    static const struct {
        const char *name;
        SirBody *(*build)(Hb *);
        const char *frag;
    } cases[] = {
        { "unset terminator", bad_unset_term, "invalid terminator kind 255" },
        { "goto out of range", bad_goto_target, "goto target B99 out of range" },
        { "local out of range", bad_local_place, "local _99 out of range" },
        { "rvalue operand count", bad_rvalue_shape, "needs 2 operands, has 1" },
        { "storage-dead not live", bad_storage_dead, "storage-dead of local _1 that is not live" },
        { "loan never defined", bad_loan_undefined, "loan l0 is never defined by a borrow" },
        { "loan defined twice", bad_loan_twice, "loan l0 defined more than once" },
        { "diverging call successor", bad_diverging_succ, "diverging call has successor B0" },
        { "non-diverging call target", bad_nondiv_no_target, "non-diverging call has no target" },
        { "switch else out of range", bad_switch_else, "switch otherwise target B99 out of range" },
        { "closure index out of range", bad_closure_index, "closure c0 out of range (0 closures)" },
        { "point numbering", bad_points, "B0: first point P5, expected P0" },
        { "entry out of range", bad_entry, "entry block B9 out of range (1 blocks)" },
        { "invalid statement kind", bad_stmt_kind, "invalid statement kind 99" },
        { "invalid local flags", bad_local_flags, "local _0 has invalid flags 0x" },
        { "non-two-phase activation", bad_loan_activation, "activated loan l0 is not two-phase" },
    };
    Hb f;
    size_t i;

    HB_init(&f);
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        SirBody *b = cases[i].build(&f);
        int rc = 0;
        char *err = verify_err(b, &rc);

        if (rc != 1) {
            fprintf(stderr, "verify accepted malformed body (%s)\n", cases[i].name);
            sc_fails++;
        }
        if (!err || !strstr(err, cases[i].frag)) {
            fprintf(stderr, "verify error for %s missing [%s]: %s\n", cases[i].name,
                    cases[i].frag, err ? err : "(null)");
            sc_fails++;
        }
        free(err);
    }
    HB_free(&f);
}

int main(void) {
    test_dump_main();
    test_dump_fragments();
    test_dump_terminators();
    test_verify_good();
    test_verify_bad();
    TEST_MAIN_END();
}
