#ifndef SC_TEST_SIRFIX_H
#define SC_TEST_SIRFIX_H

/* M5a A04: unit-test fixture for SIR and the borrow checker (also used by M9).

   SIR and every checker pass see types only through the `TyView` vtable
   (`sir/tyview.h`); only `src/sir/tyview_real.c` includes the M3/M4 type
   headers.  This fixture builds a mock `TyView` over test-local type objects
   (`HbTy`) and hand-built SIR bodies, so tests for ownership, drop
   elaboration, regions, conflicts, unsafe checks and the M9 concurrency
   passes need no front end at all.

   A test-local `HbTy` is addressed directly as a `SirTy` (a `const struct
   Type *`): the mock callbacks cast the handle back to `HbTy` and answer from
   its fields.  No real M3 `Type` is created or read.  Tests may mutate a type
   after creating it (`HB_tyof(t)->is_copy = false;`) or override one callback
   in `f->view` when a test needs a behaviour the defaults do not give.

   Typical use:

       Hb f; HB_init(&f);
       SirBody *b = HB_body(&f, "main");
       SirTy i32 = f.t_i32;
       SirLocal x = HB_local(&f, b, i32, "x", LF_VAR);
       SirLocal y = HB_local(&f, b, i32, "y", LF_VAR);
       SirBlock blk = HB_block(b);
       b->entry = blk;
       HB_stmt(b, blk, HB_st_assign(&f, HB_place(&f, b, x),
                                    HB_rv_use(&f, i32, HB_op_local(&f, b, y, SO_COPY)), 0));
       HB_term(b, blk, HB_return(&f));
       HB_finish(b);
       HB_free(&f);

   Everything is `static inline` except the calls into the real SIR
   constructors and support functions (`sir_body_new`, `sir_new_local`,
   `sir_new_block`, `sir_push_stmt`, `sir_set_term`, `sir_new_loan`,
   `sir_place_local`, `sir_place_proj`, `sir_classify_locals`, `sir_number`,
   `intrin_flags`), which live in `libcomp.a`; unit tests link it.

   Hand-SIR helpers carry the `HB_` prefix: `HB_body`, `HB_local`, `HB_block`,
   `HB_place*`, `HB_op*`, `HB_rv*`, `HB_st_*`, `HB_loan`, `HB_org*`, the
   terminators `HB_goto`/`HB_switch`/`HB_return`/`HB_trap`, and the
   intrinsic-call helpers `HB_callee_intrin`, `HB_intrin_call`,
   `HB_intrin_call0` and `HB_intrin_has`.

   `HB_init`/`HB_free` own all storage (arena and intern table).  Types and
   bodies share the fixture arena and are released together. */

#include <string.h>

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"
#include "diag.h"
#include "sir/intrin.h"
#include "sir/sir.h"
#include "sir/tyview.h"
#include "check/check.h"
#include "check/sig.h"

/* ---- test-local type objects (the mock TyView's backing store) ---- */

typedef struct HbVariant {
    const struct HbTy *const *fields;
    uint32_t nfields;
} HbVariant;

typedef struct HbTy {
    SirTyKind kind;
    const struct HbTy *const *args;     /* pointee / element / tuple elems / type args */
    uint32_t nargs;
    const struct HbTy *const *fields;   /* struct, union */
    uint32_t nfields;
    const HbVariant *variants;          /* enum */
    uint32_t nvariants;
    uint32_t len;                       /* STK_ARRAY element count */
    bool is_copy;                       /* TyView.is_copy */
    bool needs_drop;                    /* TyView.needs_drop */
    bool has_drop_sat;                  /* TyView.has_drop_sat */
    bool gc_carrying;                   /* TyView.gc_carrying */
    bool interior_mut;                  /* TyView.interior_mut */
    uint32_t sat;                       /* bit (1u << SirReq) set: protocol implemented */
    const SirSlot *slots;               /* canonical region slots */
    uint32_t nslots;
    const uint8_t *drop_mask;           /* 1 = drop-live slot */
    uint32_t ndrop;
    const char *name;                   /* TyView.print; NULL prints "<ty>" */
} HbTy;

typedef struct Hb {
    Arena *a;
    Interner *names;
    Pos at;                             /* default position for origins and locals */
    TyView view;                        /* mock vtable; tests may override fields */
    const TyView *tv;                   /* == &view */
    SirTy t_i32, t_i64, t_f64, t_bool, t_char, t_str, t_void;
} Hb;

/* The test-local object behind a `SirTy` handle (writable: tests adjust
   traits and slot tables in place). */
static inline HbTy *HB_tyof(SirTy t) {
    return (HbTy *)t;
}

/* Allocates a zeroed type object of KIND (no children, no traits). */
static inline SirTy HB_ty_new(Hb *f, SirTyKind kind) {
    HbTy *t = arena_alloc(f->a, sizeof *t);

    t->kind = kind;
    return (SirTy)t;
}

/* Allocates a zeroed type object of KIND named NAME (the pointer is kept, so
   pass a literal or arena-owned string). */
static inline SirTy HB_ty_named(Hb *f, SirTyKind kind, const char *name) {
    SirTy t = HB_ty_new(f, kind);

    HB_tyof(t)->name = name;
    return t;
}

static inline Sym HB_sym(Hb *f, const char *s) {
    return s ? intern(f->names, s, strlen(s)) : 0;
}

/* ---- the mock TyView callbacks ---- */

static inline SirTyKind sfix_tv_kind(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->kind : STK_VOID;
}

static inline uint32_t sfix_tv_nargs(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->nargs : 0;
}

static inline SirTy sfix_tv_arg(void *cx, SirTy t, uint32_t i) {
    (void)cx;
    if (!t || i >= HB_tyof(t)->nargs)
        return NULL;
    return (SirTy)HB_tyof(t)->args[i];
}

static inline uint32_t sfix_tv_nfields(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->nfields : 0;
}

static inline SirTy sfix_tv_field(void *cx, SirTy t, uint32_t i) {
    (void)cx;
    if (!t || i >= HB_tyof(t)->nfields)
        return NULL;
    return (SirTy)HB_tyof(t)->fields[i];
}

static inline uint32_t sfix_tv_nvariants(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->nvariants : 0;
}

static inline uint32_t sfix_tv_nvfields(void *cx, SirTy t, uint32_t v) {
    (void)cx;
    if (!t || v >= HB_tyof(t)->nvariants)
        return 0;
    return HB_tyof(t)->variants[v].nfields;
}

static inline SirTy sfix_tv_vfield(void *cx, SirTy t, uint32_t v, uint32_t i) {
    const HbVariant *var;

    (void)cx;
    if (!t || v >= HB_tyof(t)->nvariants)
        return NULL;
    var = &HB_tyof(t)->variants[v];
    if (i >= var->nfields)
        return NULL;
    return (SirTy)var->fields[i];
}

static inline bool sfix_tv_is_copy(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->is_copy : false;
}

static inline bool sfix_tv_needs_drop(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->needs_drop : false;
}

static inline bool sfix_tv_has_drop_sat(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->has_drop_sat : false;
}

static inline bool sfix_tv_gc_carrying(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->gc_carrying : false;
}

static inline bool sfix_tv_interior_mut(void *cx, SirTy t) {
    (void)cx;
    return t ? HB_tyof(t)->interior_mut : false;
}

static inline bool sfix_tv_sat(void *cx, SirTy t, SirReq r) {
    (void)cx;
    return t ? (HB_tyof(t)->sat & (1u << (unsigned)r)) != 0 : false;
}

static inline uint32_t sfix_tv_slots(void *cx, SirTy t, SirSlot *out, uint32_t cap) {
    const HbTy *h = t ? HB_tyof(t) : NULL;
    uint32_t n = h ? h->nslots : 0;

    (void)cx;
    if (n > cap)
        n = cap;
    if (out && n)
        memcpy(out, h->slots, (size_t)n * sizeof *out);
    return n;
}

static inline uint32_t sfix_tv_drop_slots(void *cx, SirTy t, uint8_t *mask, uint32_t cap) {
    const HbTy *h = t ? HB_tyof(t) : NULL;
    uint32_t n = h ? h->ndrop : 0;

    (void)cx;
    if (n > cap)
        n = cap;
    if (mask && n)
        memcpy(mask, h->drop_mask, (size_t)n * sizeof *mask);
    return n;
}

static inline void sfix_tv_print(void *cx, SirTy t, FILE *out) {
    const HbTy *h = t ? HB_tyof(t) : NULL;

    (void)cx;
    fprintf(out, "%s", (h && h->name) ? h->name : "<ty>");
}

/* ---- type builders ---- */

/* A primitive-like leaf with COPY implementation when COPY is true. */
static inline SirTy sfix_leaf(Hb *f, SirTyKind kind, const char *name, bool copy) {
    SirTy t = HB_ty_named(f, kind, name);

    if (copy) {
        HB_tyof(t)->is_copy = true;
        HB_tyof(t)->sat |= 1u << SRQ_COPY;
    }
    return t;
}

/* One child (pointee, element, tuple element, ...). */
static inline SirTy HB_wrap(Hb *f, SirTyKind kind, SirTy inner) {
    SirTy t = HB_ty_new(f, kind);
    const HbTy **args = arena_alloc(f->a, sizeof *args);

    args[0] = (const HbTy *)inner;
    HB_tyof(t)->args = (const HbTy *const *)args;
    HB_tyof(t)->nargs = 1;
    return t;
}

/* The common unary constructors.  Defaults are convenience values for tests,
   not a restatement of the M3 type rules; adjust via HB_tyof. */
static inline SirTy HB_ref(Hb *f, SirTy inner) {
    SirTy t = HB_wrap(f, STK_REF, inner);

    HB_tyof(t)->is_copy = true;
    HB_tyof(t)->sat |= 1u << SRQ_COPY;
    return t;
}

static inline SirTy HB_mut(Hb *f, SirTy inner) {
    return HB_wrap(f, STK_MUT, inner);
}

static inline SirTy HB_own(Hb *f, SirTy inner) {
    SirTy t = HB_wrap(f, STK_OWN, inner);

    HB_tyof(t)->needs_drop = true;
    return t;
}

static inline SirTy HB_gc(Hb *f, SirTy inner) {
    SirTy t = HB_wrap(f, STK_GC, inner);

    HB_tyof(t)->is_copy = true;
    HB_tyof(t)->sat |= 1u << SRQ_COPY;
    HB_tyof(t)->gc_carrying = true;
    return t;
}

static inline SirTy HB_ptr(Hb *f, SirTy inner) {
    SirTy t = HB_wrap(f, STK_PTR, inner);

    HB_tyof(t)->is_copy = true;
    HB_tyof(t)->sat |= 1u << SRQ_COPY;
    return t;
}

static inline SirTy HB_slice(Hb *f, SirTy inner) {
    SirTy t = HB_wrap(f, STK_SLICE, inner);

    HB_tyof(t)->is_copy = true;
    HB_tyof(t)->sat |= 1u << SRQ_COPY;
    return t;
}

static inline SirTy HB_slice_mut(Hb *f, SirTy inner) {
    return HB_wrap(f, STK_SLICE_MUT, inner);
}

static inline SirTy HB_array(Hb *f, SirTy elem, uint32_t len) {
    SirTy t = HB_wrap(f, STK_ARRAY, elem);

    HB_tyof(t)->len = len;
    return t;
}

static inline SirTy HB_tuple(Hb *f, const SirTy *elems, uint32_t n) {
    SirTy t = HB_ty_new(f, STK_TUPLE);
    const HbTy **args = n ? arena_alloc(f->a, (size_t)n * sizeof *args) : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        args[i] = (const HbTy *)elems[i];
    HB_tyof(t)->args = (const HbTy *const *)args;
    HB_tyof(t)->nargs = n;
    return t;
}

static inline SirTy HB_struct(Hb *f, const SirTy *fields, uint32_t n) {
    SirTy t = HB_ty_new(f, STK_STRUCT);
    const HbTy **fs = n ? arena_alloc(f->a, (size_t)n * sizeof *fs) : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        fs[i] = (const HbTy *)fields[i];
    HB_tyof(t)->fields = (const HbTy *const *)fs;
    HB_tyof(t)->nfields = n;
    return t;
}

static inline HbVariant HB_variant(Hb *f, const SirTy *fields, uint32_t n) {
    HbVariant v;
    const HbTy **fs = n ? arena_alloc(f->a, (size_t)n * sizeof *fs) : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        fs[i] = (const HbTy *)fields[i];
    v.fields = (const HbTy *const *)fs;
    v.nfields = n;
    return v;
}

static inline SirTy HB_enum(Hb *f, const HbVariant *vars, uint32_t nvars) {
    SirTy t = HB_ty_new(f, STK_ENUM);
    HbVariant *vs = nvars ? arena_alloc(f->a, (size_t)nvars * sizeof *vs) : NULL;

    if (vs && vars)
        memcpy(vs, vars, (size_t)nvars * sizeof *vs);
    HB_tyof(t)->variants = vs;
    HB_tyof(t)->nvariants = nvars;
    return t;
}

/* Installs canonical region slots (kind: SirRegionKind, var: SirVariance, id)
   and, when DROP_MASK is non-NULL, the drop-live mask of the same length. */
static inline void HB_set_slots(Hb *f, SirTy t, const SirSlot *slots, uint32_t n,
                                const uint8_t *drop_mask) {
    HbTy *h = HB_tyof(t);
    SirSlot *s = n ? arena_alloc(f->a, (size_t)n * sizeof *s) : NULL;
    uint8_t *m = (n && drop_mask) ? arena_alloc(f->a, (size_t)n * sizeof *m) : NULL;

    if (s && slots)
        memcpy(s, slots, (size_t)n * sizeof *s);
    if (m)
        memcpy(m, drop_mask, (size_t)n * sizeof *m);
    h->slots = s;
    h->nslots = n;
    h->drop_mask = m;
    h->ndrop = m ? n : 0;
}

/* Convenience slot constructor: SLOT(kind, var, id). */
static inline SirSlot HB_slot(uint8_t kind, uint8_t var, uint32_t id) {
    SirSlot s;

    s.kind = kind;
    s.var = var;
    s.id = id;
    return s;
}

/* Trait mutators. */
static inline void HB_set_copy(SirTy t, bool on) {
    HbTy *h = HB_tyof(t);

    h->is_copy = on;
    if (on)
        h->sat |= 1u << SRQ_COPY;
    else
        h->sat &= ~(1u << SRQ_COPY);
}

static inline void HB_set_drop(SirTy t, bool needs_drop, bool has_drop_sat) {
    HB_tyof(t)->needs_drop = needs_drop;
    HB_tyof(t)->has_drop_sat = has_drop_sat;
}

static inline void HB_set_sat(SirTy t, SirReq r, bool on) {
    if (on)
        HB_tyof(t)->sat |= 1u << (unsigned)r;
    else
        HB_tyof(t)->sat &= ~(1u << (unsigned)r);
}

/* ---- fixture lifetime ---- */

static inline void HB_init(Hb *f) {
    memset(f, 0, sizeof *f);
    f->a = arena_new();
    f->names = intern_new();
    f->at.file = 0;
    f->at.off = 0;
    f->view.cx = f;
    f->view.kind = sfix_tv_kind;
    f->view.nargs = sfix_tv_nargs;
    f->view.arg = sfix_tv_arg;
    f->view.nfields = sfix_tv_nfields;
    f->view.field = sfix_tv_field;
    f->view.nvariants = sfix_tv_nvariants;
    f->view.nvfields = sfix_tv_nvfields;
    f->view.vfield = sfix_tv_vfield;
    f->view.is_copy = sfix_tv_is_copy;
    f->view.needs_drop = sfix_tv_needs_drop;
    f->view.has_drop_sat = sfix_tv_has_drop_sat;
    f->view.gc_carrying = sfix_tv_gc_carrying;
    f->view.interior_mut = sfix_tv_interior_mut;
    f->view.sat = sfix_tv_sat;
    f->view.slots = sfix_tv_slots;
    f->view.drop_slots = sfix_tv_drop_slots;
    f->view.print = sfix_tv_print;
    f->tv = &f->view;

    /* The handful of types hand-SIR tests use most.  Integers, floats, bool,
       char and str are Copy; `void` is a plain leaf with no traits. */
    f->t_i32 = sfix_leaf(f, STK_INT, "i32", true);
    f->t_i64 = sfix_leaf(f, STK_INT, "i64", true);
    f->t_f64 = sfix_leaf(f, STK_FLOAT, "f64", true);
    f->t_bool = sfix_leaf(f, STK_BOOL, "bool", true);
    f->t_char = sfix_leaf(f, STK_CHAR, "char", true);
    f->t_str = sfix_leaf(f, STK_STR, "str", true);
    f->t_void = sfix_leaf(f, STK_VOID, "void", false);
}

static inline void HB_free(Hb *f) {
    intern_free(f->names);
    arena_free(f->a);
    memset(f, 0, sizeof *f);
}

/* Resolves one of the fixture's builtin names ("i32", "i64", "f64", "bool",
   "char", "str", "void"); NULL when unknown. */
static inline SirTy HB_prim(Hb *f, const char *name) {
    if (!name)
        return NULL;
    if (strcmp(name, "i32") == 0)
        return f->t_i32;
    if (strcmp(name, "i64") == 0)
        return f->t_i64;
    if (strcmp(name, "f64") == 0)
        return f->t_f64;
    if (strcmp(name, "bool") == 0)
        return f->t_bool;
    if (strcmp(name, "char") == 0)
        return f->t_char;
    if (strcmp(name, "str") == 0)
        return f->t_str;
    if (strcmp(name, "void") == 0)
        return f->t_void;
    return NULL;
}

/* ---- hand-SIR: bodies, locals, blocks ---- */

/* A body over the mock TyView with no locals and no blocks; DECL is
   SIR_NONE (hand-built SIR has no HIR declaration). */
static inline SirBody *HB_body(Hb *f, const char *name) {
    return sir_body_new(f->a, HB_sym(f, name), SIR_NONE, f->at, f->tv);
}

static inline SirLocal HB_local(Hb *f, SirBody *b, SirTy ty, const char *name, uint16_t flags) {
    return sir_new_local(b, ty, HB_sym(f, name), flags, f->at);
}

static inline SirBlock HB_block(SirBody *b) {
    return sir_new_block(b);
}

static inline void HB_stmt(SirBody *b, SirBlock blk, SirStmt s) {
    sir_push_stmt(b, blk, s);
}

static inline void HB_term(SirBody *b, SirBlock blk, SirTerm t) {
    sir_set_term(b, blk, t);
}

/* Classifies the locals from the mock TyView and numbers the points; returns
   npoints.  Tests that set LF_* by hand skip the classification. */
static inline uint32_t HB_finish(SirBody *b) {
    sir_classify_locals(b);
    return sir_number(b);
}

/* ---- origins ---- */

static inline SirOrigin HB_org(Hb *f) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.pos = f->at;
    o.hir = SIR_NONE;
    o.hexpr = NULL;
    o.defer = SIR_NONE;
    o.edge = 0;
    return o;
}

static inline SirOrigin HB_org_at(Hb *f, HirId hir) {
    SirOrigin o = HB_org(f);

    o.hir = hir;
    return o;
}

/* ---- places ---- */

/* A place that names no local: the dest of a call whose result is discarded.
   Verify and passes read `id` as the local index, so SIR_NONE marks absence. */
static inline SirPlace HB_no_place(void) {
    SirPlace p;

    memset(&p, 0, sizeof p);
    p.base = PB_LOCAL;
    p.id = SIR_NONE;
    return p;
}

static inline SirPlace HB_place(Hb *f, SirBody *b, SirLocal l) {
    (void)f;
    return sir_place_local(b, l);
}

static inline SirPlace HB_place_global(Hb *f, SirBody *b, uint32_t id) {
    SirPlace p;

    (void)f;
    (void)b;
    memset(&p, 0, sizeof p);
    p.base = PB_GLOBAL;
    p.id = id;
    return p;
}

static inline SirPlace HB_field(Hb *f, SirBody *b, SirPlace base, uint32_t idx, SirTy ty) {
    SirProj pr;

    (void)f;
    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_FIELD;
    pr.idx = idx;
    pr.key = SIR_NONE;
    pr.ty = ty;
    return sir_place_proj(b, base, pr);
}

static inline SirPlace HB_index(Hb *f, SirBody *b, SirPlace base, SirLocal key, SirTy ty) {
    SirProj pr;

    (void)f;
    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_INDEX;
    pr.key = key;
    pr.ty = ty;
    return sir_place_proj(b, base, pr);
}

static inline SirPlace HB_deref(Hb *f, SirBody *b, SirPlace base, SirTy ty) {
    SirProj pr;

    (void)f;
    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_DEREF;
    pr.key = SIR_NONE;
    pr.ty = ty;
    return sir_place_proj(b, base, pr);
}

static inline SirPlace HB_downcast(Hb *f, SirBody *b, SirPlace base, uint32_t variant, SirTy ty) {
    SirProj pr;

    (void)f;
    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_DOWNCAST;
    pr.idx = variant;
    pr.key = SIR_NONE;
    pr.ty = ty;
    return sir_place_proj(b, base, pr);
}

/* ---- operands ---- */

/* Returns an operand one past the last local: the "no local" marker for an
   empty argument list or a result that is not stored. */
static inline SirOperand HB_op_place(SirPlace p, SirTy ty, uint8_t kind) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = kind;
    o.place = p;
    o.ty = ty;
    return o;
}

static inline SirOperand HB_op_local(Hb *f, SirBody *b, SirLocal l, uint8_t kind) {
    return HB_op_place(HB_place(f, b, l), b->locals[l].ty, kind);
}

static inline SirOperand HB_op_copy(Hb *f, SirBody *b, SirLocal l) {
    return HB_op_local(f, b, l, SO_COPY);
}

static inline SirOperand HB_op_move(Hb *f, SirBody *b, SirLocal l) {
    return HB_op_local(f, b, l, SO_MOVE);
}

/* A constant operand of TYPE.  The embedded SirConst is zeroed; hand-SIR
   tests that need a particular literal value cannot set it through this
   header because sir.h's constant representation is private to the builder
   and M6. */
static inline SirOperand HB_op_const(SirTy ty) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    return o;
}

/* ---- rvalues ---- */

static inline const SirOperand *sfix_operands(Hb *f, const SirOperand *ops, uint32_t n) {
    SirOperand *p;

    if (!ops || n == 0)
        return NULL;
    p = arena_alloc(f->a, (size_t)n * sizeof *p);
    memcpy(p, ops, (size_t)n * sizeof *p);
    return p;
}

static inline SirRvalue HB_rv(uint8_t kind, SirTy ty) {
    SirRvalue rv;

    memset(&rv, 0, sizeof rv);
    rv.kind = kind;
    rv.ty = ty;
    return rv;
}

static inline SirRvalue HB_rv_ops(Hb *f, RvKind kind, SirTy ty, const SirOperand *ops, uint32_t n) {
    SirRvalue rv = HB_rv((uint8_t)kind, ty);

    rv.n = n;
    rv.ops = sfix_operands(f, ops, n);
    return rv;
}

static inline SirRvalue HB_rv_1(Hb *f, RvKind kind, SirTy ty, uint8_t sub, SirOperand a) {
    SirRvalue rv = HB_rv_ops(f, kind, ty, &a, 1);

    rv.sub = sub;
    return rv;
}

static inline SirRvalue HB_rv_use(Hb *f, SirTy ty, SirOperand a) {
    return HB_rv_1(f, RV_USE, ty, 0, a);
}

static inline SirRvalue HB_rv_unary(Hb *f, SirTy ty, uint8_t op, SirOperand a) {
    return HB_rv_1(f, RV_UNARY, ty, op, a);
}

static inline SirRvalue HB_rv_binary(Hb *f, SirTy ty, uint8_t op, SirOperand a, SirOperand b) {
    SirOperand ops[2];
    SirRvalue rv;

    ops[0] = a;
    ops[1] = b;
    rv = HB_rv_ops(f, RV_BINARY, ty, ops, 2);
    rv.sub = op;
    return rv;
}

static inline SirRvalue HB_rv_cast(Hb *f, SirTy ty, SirCastKind ck, SirOperand a) {
    return HB_rv_1(f, RV_CAST, ty, (uint8_t)ck, a);
}

static inline SirRvalue HB_rv_box(Hb *f, SirTy ty, SirOperand a, bool traced) {
    SirRvalue rv = HB_rv_1(f, RV_BOX, ty, 0, a);

    rv.traced = traced ? 1 : 0;
    return rv;
}

static inline SirRvalue HB_rv_agg(Hb *f, SirTy ty, SirAggKind ak, const SirOperand *ops, uint32_t n) {
    SirRvalue rv = HB_rv_ops(f, RV_AGG, ty, ops, n);

    rv.sub = (uint8_t)ak;
    return rv;
}

/* A borrow rvalue: `kind` is SB_SHARED, SB_MUT or SB_MUT_2PHASE; LOAN is the
   loan the builder (or HB_loan) created for it. */
static inline SirRvalue HB_rv_ref(Hb *f, SirTy ty, SirBorrowKind bk, SirPlace place, SirLoan loan) {
    SirRvalue rv = HB_rv(RV_REF, ty);

    (void)f;
    rv.sub = (uint8_t)bk;
    rv.place = place;
    rv.loan = loan;
    return rv;
}

static inline SirRvalue HB_rv_len(Hb *f, SirTy ty, SirPlace place) {
    SirRvalue rv = HB_rv(RV_LEN, ty);

    (void)f;
    rv.place = place;
    rv.loan = SIR_NONE;
    return rv;
}

static inline SirRvalue HB_rv_discr(Hb *f, SirTy ty, SirPlace place) {
    SirRvalue rv = HB_rv(RV_DISCR, ty);

    (void)f;
    rv.place = place;
    rv.loan = SIR_NONE;
    return rv;
}

/* CLOSURE: index into SirBody.closures; OPS are the capture temps and
   by-value captures (all moved). */
static inline SirRvalue HB_rv_closure(Hb *f, SirTy ty, uint32_t closure, const SirOperand *ops, uint32_t n) {
    SirRvalue rv = HB_rv_ops(f, RV_CLOSURE, ty, ops, n);

    rv.closure = closure;
    return rv;
}

/* ---- statements ---- */

static inline SirStmt HB_st_assign(Hb *f, SirPlace dst, SirRvalue rv, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_ASSIGN;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.assign.dst = dst;
    s.u.assign.rv = rv;
    return s;
}

static inline SirStmt HB_st_drop(Hb *f, SirPlace place, SirDropKind dk, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_DROP;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.drop.place = place;
    s.u.drop.dk = (uint8_t)dk;
    return s;
}

static inline SirStmt HB_st_free(Hb *f, SirPlace place, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_FREE;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.place = place;
    return s;
}

static inline SirStmt HB_st_consume(Hb *f, SirPlace place, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_CONSUME;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.place = place;
    return s;
}

static inline SirStmt HB_st_storage(Hb *f, SirLocal local, bool live, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = live ? ST_STORAGE_LIVE : ST_STORAGE_DEAD;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.local = local;
    return s;
}

static inline SirStmt HB_st_defer_arm(Hb *f, uint32_t id, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_DEFER_ARM;
    s.flags = flags;
    s.org = HB_org(f);
    s.u.id = id;
    return s;
}

static inline SirStmt HB_st_unsafe(Hb *f, bool begin, uint8_t flags) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = begin ? ST_UNSAFE_BEGIN : ST_UNSAFE_END;
    s.flags = flags;
    s.org = HB_org(f);
    return s;
}

/* ---- loans ---- */

/* Adds a loan for PLACE: KIND is the borrow kind (SB_SHARED, SB_MUT,
   SB_MUT_2PHASE), FLAVOR a LV_* value, TWO_PHASE whether activation is
   deferred to a call.  Reserve/activate points are left SIR_NONE:
   loanflow_compute fills them after the final numbering. */
static inline SirLoan HB_loan(Hb *f, SirBody *b, SirBorrowKind kind, uint8_t flavor,
                              bool two_phase, SirPlace place) {
    SirLoanInfo li;

    memset(&li, 0, sizeof li);
    li.kind = (uint8_t)kind;
    li.flavor = flavor;
    li.two_phase = two_phase ? 1 : 0;
    li.place = place;
    li.reserve = SIR_NONE;
    li.activate = SIR_NONE;
    li.org = HB_org(f);
    return sir_new_loan(b, li);
}

/* ---- terminators ---- */

static inline SirTerm HB_term_base(Hb *f, SirTermKind kind) {
    SirTerm t;

    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)kind;
    t.org = HB_org(f);
    return t;
}

static inline SirTerm HB_goto(Hb *f, SirBlock target) {
    SirTerm t = HB_term_base(f, TM_GOTO);

    t.u.go = target;
    return t;
}

static inline SirTerm HB_return(Hb *f) {
    return HB_term_base(f, TM_RETURN);
}

static inline SirTerm HB_trap(Hb *f, uint8_t trap_kind, SirOperand msg) {
    SirTerm t = HB_term_base(f, TM_TRAP);

    t.u.trap.trap_kind = trap_kind;
    t.u.trap.msg = msg;
    return t;
}

static inline SirTerm HB_switch(Hb *f, SirOperand discr, const SirCase *cases, uint32_t ncase,
                                SirBlock otherwise, SwitchOrigin origin_kind, HirId cond,
                                HirId cond_whole, uint32_t loop) {
    SirTerm t = HB_term_base(f, TM_SWITCH);
    SirCase *cs = NULL;

    if (cases && ncase) {
        cs = arena_alloc(f->a, (size_t)ncase * sizeof *cs);
        memcpy(cs, cases, (size_t)ncase * sizeof *cs);
    }
    t.u.sw.discr = discr;
    t.u.sw.ncase = ncase;
    t.u.sw.cases = cs;
    t.u.sw.otherwise = otherwise;
    t.u.sw.origin_kind = (uint8_t)origin_kind;
    t.u.sw.cond = cond;
    t.u.sw.cond_whole = cond_whole;
    t.u.sw.loop = loop;
    return t;
}

/* ---- calls and intrinsic calls ---- */

static inline SirCallee HB_callee_intrin(IntrinId id) {
    SirCallee c;
    uint32_t fl = intrin_flags(id);

    memset(&c, 0, sizeof c);
    c.kind = CL_INTRINSIC;
    c.decl = SIR_NONE;
    c.intrinsic = (uint16_t)id;
    c.is_unsafe = (fl & (uint32_t)IF_UNSAFE) ? 1 : 0;
    c.diverges = (fl & (uint32_t)IF_DIVERGES) ? 1 : 0;
    return c;
}

static inline SirCallee HB_callee_fn(HirId decl, SirSig *sig) {
    SirCallee c;

    memset(&c, 0, sizeof c);
    c.kind = CL_FN;
    c.decl = decl;
    c.sig = sig;
    return c;
}

static inline SirCallee HB_callee_indirect(SirOperand fnval, SirSig *sig) {
    SirCallee c;

    memset(&c, 0, sizeof c);
    c.kind = CL_INDIRECT;
    c.decl = SIR_NONE;
    c.sig = sig;
    c.fnval = fnval;
    return c;
}

/* A call terminator with CALLEE, args copied into the fixture arena, result
   DEST (HB_no_place() when discarded), successor TARGET (SIR_NONE for a
   diverging call) and the two-phase loans activated here (ACT/NACT). */
static inline SirTerm HB_call(Hb *f, SirCallee callee, const SirOperand *args, uint32_t nargs,
                              SirPlace dest, SirBlock target, const SirLoan *act, uint32_t nact) {
    SirTerm t = HB_term_base(f, TM_CALL);
    SirLoan *a = NULL;

    if (act && nact) {
        a = arena_alloc(f->a, (size_t)nact * sizeof *a);
        memcpy(a, act, (size_t)nact * sizeof *a);
    }
    t.u.call.callee = callee;
    t.u.call.nargs = nargs;
    t.u.call.args = sfix_operands(f, args, nargs);
    t.u.call.dest = dest;
    t.u.call.target = target;
    t.u.call.nact = nact;
    t.u.call.act = a;
    return t;
}

/* An intrinsic call terminator: CL_INTRINSIC with ID, flags taken from
   `intrin.def` (unsafe and diverging bits included). */
static inline SirTerm HB_intrin_call(Hb *f, IntrinId id, const SirOperand *args, uint32_t nargs,
                                     SirPlace dest, SirBlock target, const SirLoan *act, uint32_t nact) {
    return HB_call(f, HB_callee_intrin(id), args, nargs, dest, target, act, nact);
}

/* Sugar for an intrinsic call with no arguments and no activation list. */
static inline SirTerm HB_intrin_call0(Hb *f, IntrinId id, SirPlace dest, SirBlock target) {
    return HB_intrin_call(f, id, NULL, 0, dest, target, NULL, 0);
}

/* True when `intrin.def` gives ID the flag FLAG (IF_UNSAFE, IF_SCOPE_ENTER,
   IF_CAPTURES, ...).  M9 tests use it to assert the table without spelling
   flag bits. */
static inline bool HB_intrin_has(IntrinId id, IntrinFlag flag) {
    return (intrin_flags(id) & (uint32_t)flag) != 0;
}

/* ---- signatures and CheckCx ---- */

/* A minimal SirSig: return type RET, no lifetimes, bounds, parameters or
   slots, no receiver, not diverging, not unsafe.  Tests set the remaining
   fields directly (`HB_sig(&f, ret)->diverges = true;`). */
static inline SirSig *HB_sig(Hb *f, SirTy ret) {
    SirSig *s = arena_alloc(f->a, sizeof *s);

    s->ret = ret;
    return s;
}

/* A signature with NPARAM parameter types (no slot lists). */
static inline SirSig *HB_sig_params(Hb *f, const SirTy *params, uint32_t nparam, SirTy ret) {
    SirSig *s = HB_sig(f, ret);
    SirTy *ps = nparam ? arena_alloc(f->a, (size_t)nparam * sizeof *ps) : NULL;

    if (ps && params)
        memcpy(ps, params, (size_t)nparam * sizeof *ps);
    s->nparam = nparam;
    s->param = ps;
    return s;
}

/* A zeroed CheckCx wired to DIAGS; sigs, sema, gen and tc stay NULL.  Passes
   that only report through `cx->diags` work with this as is; tests needing a
   signature cache fill `cx->sigs` themselves. */
static inline void HB_cx(Hb *f, CheckCx *cx, Diags *diags) {
    (void)f;
    memset(cx, 0, sizeof *cx);
    cx->diags = diags;
}

#endif
