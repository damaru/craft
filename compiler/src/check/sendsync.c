/* Send/Sync rule engine (borrowck; spec/concurrency.md §3; Q57;
 * spec/generics.md §5; compiler/docs/sir.md "Globals, GC and Send/Sync").
 *
 * The structural table lives in `tab/sendsync.def`: one row per line of the
 * concurrency §3 table. The engine walks a type through a small callback
 * view (`SsOps`), so the same rules answer for the checker's `TyView` (SIR
 * and hand-built unit tests) and for the generics stage's real `Type *` values (the
 * `GenHooks.send_sync` callback and `sendsync_is_send`/`sendsync_is_sync`).
 *
 * Order of the answer:
 *   1. an explicit `unsafe implement Send`/`Sync` (the generics stage's implementation table;
 *      for TyView the `sat` callback, which for the real view goes through
 *      `req_resolve`);
 *   2. a GC-carrying type (including `Dyn` and `gc((A) -> R)`): never
 *      `Send`/`Sync` unless (1) applies;
 *   3. the structural row of the outer constructor.
 *
 * ADTs derive `Send`/`Sync` when every field of every variant is
 * `Send`/`Sync` (`own`, arrays, tuples, structs, enums). The library types
 * with their own rows (`Cell`, `RefCell`, `Rc`, `Ref`, `RefMut`,
 * `MutexGuard`, `ReadGuard`, `WriteGuard`, `Task`, `JmpBuf`) are classified
 * by their head name before the field rule; a component with a no/no row
 * (`ptr`, `gc`, `Rc`, guards, `JmpBuf`) is the structural opt-out that makes
 * an enclosing ADT neither `Send` nor `Sync`. Recursive ADTs are
 * coinductive: a type already on the walk stack is assumed to implement the
 * question, so `struct Node { next: own(Node) }` is `Send`/`Sync` when its
 * other fields are.
 *
 * A closure type carries no capture information (`TyView` and `Type` only
 * hold the function signature); `sendsync_run` checks every task capture
 * operand explicitly, so the type-level answer for a non-GC closure is yes
 * here. A `gc` closure is GC-carrying and therefore no.
 *
 * `check_register_gen_hooks` installs the structural answer as the generics stage's
 * `GenHooks.send_sync` callback. The callback never re-enters
 * `req_resolve`: it answers structurally, and the generics stage's dispatch consults the
 * explicit implementation table itself when the structural answer is no (the
 * engine also consults `sattab_candidates` directly, so nested explicit
 * implementations are honoured without recursion). */

#include <stdio.h>
#include <string.h>

#include "sendsync.h"

#include "base/codes.h"
#include "intern.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/sema.h"
#include "sema/traits.h"
#include "sema/tyops.h"
#include "sema/types.h"

/* ---- static reason texts ---- */

static const char *const R_PTR =
    "a raw pointer `ptr(T)` is neither `Send` nor `Sync`";
static const char *const R_GC =
    "a `gc(T)` value or GC-carrying type is neither `Send` nor `Sync`";
static const char *const R_RC =
    "a single-threaded `Rc(T)` is never `Send`";
static const char *const R_CELL_SYNC =
    "a single-threaded cell `Cell(T)` / `RefCell(T)` is never `Sync`";
static const char *const R_GUARD =
    "a `Ref` / `RefMut` guard is neither `Send` nor `Sync`";
static const char *const R_LOCK_SEND =
    "a `MutexGuard` / `ReadGuard` / `WriteGuard` is never `Send`";
static const char *const R_JMPBUF =
    "a `JmpBuf` is neither `Send` nor `Sync`";
static const char *const R_TASK_SEND =
    "a `Task(s, T)` handle is not `Send` (it stays in its scope's task)";
static const char *const R_DYN_SEND =
    "a trait object is `Send` only with the `Send` bound written in its type";
static const char *const R_DYN_SYNC =
    "a trait object is `Sync` only with the `Sync` bound written in its type";
static const char *const R_DYNREF =
    "a shared trait object is `Send`/`Sync` only with the `Sync` bound written in its type";
static const char *const R_PARAM =
    "an abstract type parameter has no structural `Send`/`Sync` answer";
static const char *const R_UNKNOWN =
    "a type component is not `Send`/`Sync`";

/* ---- callback view over a type representation ---- */

typedef struct SsOps {
    void *cx;
    SirTyKind (*kind)(void *, SirTy);
    uint32_t (*nargs)(void *, SirTy);
    SirTy (*arg)(void *, SirTy, uint32_t);
    uint32_t (*nfields)(void *, SirTy);
    SirTy (*field)(void *, SirTy, uint32_t);
    uint32_t (*nvariants)(void *, SirTy);
    uint32_t (*nvfields)(void *, SirTy, uint32_t);
    SirTy (*vfield)(void *, SirTy, uint32_t, uint32_t);
    bool (*gc_carrying)(void *, SirTy);
    const char *(*head_name)(void *, SirTy);
    uint8_t (*dyn_bounds)(void *, SirTy);
    bool (*explicit_sat)(void *, SirTy, bool want_sync);
} SsOps;

typedef struct SsEv {
    const SsOps *op;
    const char **reason;
    SirTy stack[64];
    uint32_t depth;
} SsEv;

static bool ss_fail(SsEv *e, const char *why) {
    if (e->reason && !*e->reason)
        *e->reason = why;
    return false;
}

/* Which library-type row a head name selects (tab/sendsync.def). */
typedef enum { SSP_NONE, SSP_TASK, SSP_CELL, SSP_RC, SSP_CELL_GUARD,
               SSP_LOCK_GUARD, SSP_JMPBUF } SsSpecial;

static SsSpecial ss_special_of(const char *n) {
    if (!n || !n[0])
        return SSP_NONE;
    if (strcmp(n, "Task") == 0)
        return SSP_TASK;
    if (strcmp(n, "Cell") == 0 || strcmp(n, "RefCell") == 0)
        return SSP_CELL;
    if (strcmp(n, "Rc") == 0)
        return SSP_RC;
    if (strcmp(n, "Ref") == 0 || strcmp(n, "RefMut") == 0)
        return SSP_CELL_GUARD;
    if (strcmp(n, "MutexGuard") == 0 || strcmp(n, "ReadGuard") == 0 ||
        strcmp(n, "WriteGuard") == 0)
        return SSP_LOCK_GUARD;
    if (strcmp(n, "JmpBuf") == 0)
        return SSP_JMPBUF;
    return SSP_NONE;
}

static bool ss_eval(SsEv *e, SirTy t, bool want_sync);

/* First type argument of a type; for a mock/erased aggregate represented
 * with fields only, its first field stands in for the type argument. */
static SirTy ss_arg0(SsEv *e, SirTy t) {
    const SsOps *op = e->op;
    SirTy a = (op->arg && op->nargs && op->nargs(op->cx, t) > 0)
        ? op->arg(op->cx, t, 0) : NULL;

    if (!a && op->nfields && op->nfields(op->cx, t) > 0 && op->field)
        a = op->field(op->cx, t, 0);
    return a;
}

/* Evaluate one child type, preserving a leaf reason set by the callee. */
static bool ss_child(SsEv *e, SirTy t, bool want_sync) {
    if (!t)
        return true;
    return ss_eval(e, t, want_sync);
}

static bool ss_eval_fields(SsEv *e, SirTy t, bool want_sync) {
    uint32_t i, n = e->op->nfields ? e->op->nfields(e->op->cx, t) : 0;

    for (i = 0; i < n; i++) {
        SirTy ft = e->op->field ? e->op->field(e->op->cx, t, i) : NULL;

        if (!ss_child(e, ft, want_sync))
            return false;
    }
    return true;
}

static bool ss_eval_variants(SsEv *e, SirTy t, bool want_sync) {
    uint32_t v, nv = e->op->nvariants ? e->op->nvariants(e->op->cx, t) : 0;

    for (v = 0; v < nv; v++) {
        uint32_t i, nf = e->op->nvfields
            ? e->op->nvfields(e->op->cx, t, v) : 0;

        for (i = 0; i < nf; i++) {
            SirTy ft = e->op->vfield
                ? e->op->vfield(e->op->cx, t, v, i) : NULL;

            if (!ss_child(e, ft, want_sync))
                return false;
        }
    }
    return true;
}

static bool ss_eval(SsEv *e, SirTy t, bool want_sync) {
    const SsOps *op = e->op;
    SirTyKind k;
    uint32_t i, n;
    bool ok = true;
    const char *name;
    SsSpecial sp;

    if (!t || !op)
        return true;
    if (op->explicit_sat && op->explicit_sat(op->cx, t, want_sync))
        return true;
    for (i = 0; i < e->depth; i++)
        if (e->stack[i] == t)
            return true;                 /* recursive ADT: coinductive */
    if (e->depth >= (uint32_t)(sizeof e->stack / sizeof e->stack[0]))
        return true;
    e->stack[e->depth++] = t;

    if (op->gc_carrying && op->gc_carrying(op->cx, t)) {
        ok = ss_fail(e, R_GC);
        goto done;
    }
    k = op->kind ? op->kind(op->cx, t) : STK_VOID;
    switch (k) {
    case STK_INT:
    case STK_FLOAT:
    case STK_BOOL:
    case STK_CHAR:
    case STK_VOID:
    case STK_PLAIN_ENUM:
    case STK_FN:
    case STK_SCOPE_TOKEN:
    case STK_CLOSURE_REF:
    case STK_CLOSURE_MUT:
    case STK_CLOSURE_OWN:
        /* Capture-free function values and non-GC closures (captures are
         * checked at the capture site). */
        break;
    case STK_STR:
        break;
    case STK_REF:
    case STK_SLICE:
        /* Shared views: Send/Sync when the referent is Sync (the row's
         * send_rule and sync_rule are both SS_R_ARG_SYNC). */
        ok = ss_child(e, ss_arg0(e, t), true);
        break;
    case STK_MUT:
    case STK_SLICE_MUT:
    case STK_HELD:
        ok = ss_child(e, ss_arg0(e, t), want_sync);
        break;
    case STK_OWN:
    case STK_ARRAY:
        ok = ss_child(e, ss_arg0(e, t), want_sync);
        break;
    case STK_TUPLE:
        n = op->nargs ? op->nargs(op->cx, t) : 0;
        for (i = 0; ok && i < n; i++)
            ok = ss_child(e, op->arg ? op->arg(op->cx, t, i) : NULL,
                          want_sync);
        break;
    case STK_STRUCT:
    case STK_UNION:
        name = op->head_name ? op->head_name(op->cx, t) : NULL;
        sp = ss_special_of(name);
        if (sp != SSP_NONE) {
            SirTy arg0 = ss_arg0(e, t);

            switch (sp) {
            case SSP_TASK:
                if (!want_sync)
                    ok = ss_fail(e, R_TASK_SEND);
                else if (!arg0)
                    ok = ss_fail(e, R_UNKNOWN);
                else
                    ok = ss_child(e, arg0, true);
                break;
            case SSP_CELL:
                if (!want_sync)
                    ok = ss_child(e, arg0, false);
                else
                    ok = ss_fail(e, R_CELL_SYNC);
                break;
            case SSP_RC:
                ok = ss_fail(e, R_RC);
                break;
            case SSP_CELL_GUARD:
                ok = ss_fail(e, R_GUARD);
                break;
            case SSP_LOCK_GUARD:
                if (!want_sync)
                    ok = ss_fail(e, R_LOCK_SEND);
                else if (!arg0)
                    ok = ss_fail(e, R_UNKNOWN);
                else
                    ok = ss_child(e, arg0, true);
                break;
            case SSP_JMPBUF:
                ok = ss_fail(e, R_JMPBUF);
                break;
            case SSP_NONE:
            default:
                break;
            }
        } else {
            ok = ss_eval_fields(e, t, want_sync);
        }
        break;
    case STK_ENUM:
        ok = ss_eval_variants(e, t, want_sync);
        break;
    case STK_DYN_REF: {
        uint8_t b = op->dyn_bounds ? op->dyn_bounds(op->cx, t) : 0;

        if (!(b & 2u))
            ok = ss_fail(e, R_DYNREF);
        break;
    }
    case STK_DYN_MUT: {
        uint8_t b = op->dyn_bounds ? op->dyn_bounds(op->cx, t) : 0;

        if (!(b & (want_sync ? 2u : 1u)))
            ok = ss_fail(e, want_sync ? R_DYN_SYNC : R_DYN_SEND);
        break;
    }
    case STK_DYN_OWN: {
        uint8_t b = op->dyn_bounds ? op->dyn_bounds(op->cx, t) : 0;

        if (!(b & (want_sync ? 2u : 1u)))
            ok = ss_fail(e, want_sync ? R_DYN_SYNC : R_DYN_SEND);
        break;
    }
    case STK_PTR:
        ok = ss_fail(e, R_PTR);
        break;
    case STK_GC:
    case STK_CLOSURE_GC:
        ok = ss_fail(e, R_GC);
        break;
    case STK_PARAM:
        ok = ss_fail(e, R_PARAM);
        break;
    default:
        ok = ss_fail(e, R_UNKNOWN);
        break;
    }

done:
    e->depth--;
    return ok;
}

/* ---- TyView adapter ---- */

typedef struct TvSs {
    const TyView *tv;
} TvSs;

/* Standard C temporary stream capture for the print callback. Only the
 * TyView adapter uses it (the real type path formats through TyHost and
 * ty_fmt), and only for ADT head names and the rare diagnostic string. */
static size_t ss_capture_print(const TyView *tv, SirTy t, char *buf,
                               size_t cap) {
    FILE *f;
    size_t n = 0;

    if (buf && cap)
        buf[0] = '\0';
    if (!tv || !tv->print || !t || !buf || cap < 2)
        return 0;
    f = tmpfile();
    if (!f)
        return 0;
    tv->print(tv->cx, t, f);
    if (fflush(f) == 0 && fseek(f, 0, SEEK_SET) == 0) {
        size_t got = fread(buf, 1, cap - 1, f);

        buf[got] = '\0';
        n = got;
    }
    fclose(f);
    return n;
}

/* Head name of a printed type: the text before '(' (and after the last '.'
 * or '/' of a qualified spelling). */
static void ss_head_from_print(const char *s, char *out, size_t cap) {
    const char *p = s;
    const char *end;
    size_t len;

    if (!out || !cap)
        return;
    out[0] = '\0';
    if (!s)
        return;
    while (*p == ' ')
        p++;
    end = p;
    while (*end && *end != '(' && *end != '<' && *end != ' ')
        end++;
    {
        const char *q = p, *last = p;

        for (; q < end; q++)
            if (*q == '.' || *q == '/')
                last = q + 1;
        p = last;
    }
    len = (size_t)(end - p);
    if (len >= cap)
        len = cap - 1;
    memcpy(out, p, len);
    out[len] = '\0';
}

static bool tv_ss_explicit(void *cx, SirTy t, bool want_sync) {
    TvSs *c = cx;
    const TyView *tv = c ? c->tv : NULL;

    if (!tv || !tv->sat || !t)
        return false;
    return tv->sat(tv->cx, t, want_sync ? SRQ_SYNC : SRQ_SEND);
}

static const char *tv_ss_head(void *cx, SirTy t) {
    TvSs *c = cx;
    const TyView *tv = c ? c->tv : NULL;
    char buf[128];
    char head[96];
    static char out[96];

    if (!tv)
        return NULL;
    if (!ss_capture_print(tv, t, buf, sizeof buf))
        return NULL;
    ss_head_from_print(buf, head, sizeof head);
    if (!head[0])
        return NULL;
    memcpy(out, head, strlen(head) + 1);
    return out;
}

static uint8_t tv_ss_dyn_bounds(void *cx, SirTy t) {
    TvSs *c = cx;
    const TyView *tv = c ? c->tv : NULL;
    char buf[192];
    uint8_t b = 0;

    if (!tv)
        return 0;
    if (!ss_capture_print(tv, t, buf, sizeof buf))
        return 0;
    if (strstr(buf, "+ Send") != NULL)
        b |= 1u;
    if (strstr(buf, "+ Sync") != NULL)
        b |= 2u;
    return b;
}

static bool tv_ss_gc(void *cx, SirTy t) {
    TvSs *c = cx;
    const TyView *tv = c ? c->tv : NULL;

    if (!tv || !tv->gc_carrying || !t)
        return false;
    return tv->gc_carrying(tv->cx, t);
}

void ss_tv_format(const TyView *tv, SirTy t, char *buf, size_t cap) {
    if (!buf || !cap)
        return;
    if (!ss_capture_print(tv, t, buf, cap))
        buf[0] = '\0';
}

bool ss_tv_head_is(const TyView *tv, SirTy t, const char *name) {
    TvSs c;
    const char *h;
    SsOps ops;

    if (!tv || !t || !name)
        return false;
    c.tv = tv;
    memset(&ops, 0, sizeof ops);
    ops.cx = &c;
    ops.kind = tv->kind;
    ops.nargs = tv->nargs;
    ops.arg = tv->arg;
    ops.gc_carrying = tv_ss_gc;
    ops.head_name = tv_ss_head;
    ops.explicit_sat = tv_ss_explicit;
    h = tv_ss_head(&c, t);
    (void)ops;
    return h && strcmp(h, name) == 0;
}

static bool ss_tv_eval(const TyView *tv, SirTy t, bool want_sync,
                       const char **reason) {
    TvSs c;
    SsOps ops;
    SsEv ev;

    if (reason)
        *reason = NULL;
    if (!tv || !t) {
        if (reason)
            *reason = R_UNKNOWN;
        return false;
    }
    memset(&ops, 0, sizeof ops);
    memset(&ev, 0, sizeof ev);
    c.tv = tv;
    ops.cx = &c;
    ops.kind = tv->kind;
    ops.nargs = tv->nargs;
    ops.arg = tv->arg;
    ops.nfields = tv->nfields;
    ops.field = tv->field;
    ops.nvariants = tv->nvariants;
    ops.nvfields = tv->nvfields;
    ops.vfield = tv->vfield;
    ops.gc_carrying = tv_ss_gc;
    ops.head_name = tv_ss_head;
    ops.dyn_bounds = tv_ss_dyn_bounds;
    ops.explicit_sat = tv_ss_explicit;
    ev.op = &ops;
    ev.reason = reason;
    if (!ss_eval(&ev, t, want_sync)) {
        if (reason && !*reason)
            *reason = R_UNKNOWN;
        return false;
    }
    return true;
}

bool ss_tv_is_send(const TyView *tv, SirTy t, const char **reason) {
    return ss_tv_eval(tv, t, false, reason);
}

bool ss_tv_is_sync(const TyView *tv, SirTy t, const char **reason) {
    return ss_tv_eval(tv, t, true, reason);
}

/* ---- real Type adapter (generics GenHooks and sendsync_is_send/sync) ---- */

typedef struct TySs {
    CheckCx *ccx;
    TyCtx *tc;
    GenCtx *g;
    const TyHost *host;
    const Type *stack[64];   /* coinductive guard across explicit `where` checks */
    uint32_t depth;
} TySs;

static const char *ss_sym_text(const CheckCx *cx, GenCtx *g, Sym s) {
    const Interner *in = NULL;
    const char *p;

    if (!s)
        return "";
    if (g && g->in)
        in = g->in;
    else if (cx && cx->sema)
        in = cx->sema->in;
    else if (cx && cx->s)
        in = cx->s->in;
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p || !p[0])
        p = intern_str_any(s);
    return p ? p : "";
}

static SirTyKind ty_ss_kind(const Type *t, const TyHost *h, const void *from) {
    uint32_t fl;

    t = ty_prune(t);
    while (t && t->kind == TY_CONST && t->elem)
        t = ty_prune(t->elem);
    if (!t)
        return STK_VOID;
    switch (t->kind) {
    case TY_ERR:
    case TY_VAR:
    case TY_COUNT:
        return STK_VOID;
    case TY_PRIM:
        switch ((PrimKind)t->prim) {
        case P_F32: case P_F64:
            return STK_FLOAT;
        case P_BOOL:
            return STK_BOOL;
        case P_CHAR:
            return STK_CHAR;
        case P_VOID: case P_COUNT:
            return STK_VOID;
        default:
            return STK_INT;
        }
    case TY_STR:
        return STK_STR;
    case TY_PTR:
        return STK_PTR;
    case TY_OWN:
        return ty_is_closure(t) ? STK_CLOSURE_OWN : STK_OWN;
    case TY_GC:
        return ty_is_closure(t) ? STK_CLOSURE_GC : STK_GC;
    case TY_REF:
        return ty_is_closure(t) ? STK_CLOSURE_REF : STK_REF;
    case TY_MUT:
        return ty_is_closure(t) ? STK_CLOSURE_MUT : STK_MUT;
    case TY_SLICE:
        return STK_SLICE;
    case TY_SLICE_MUT:
        return STK_SLICE_MUT;
    case TY_ARRAY:
        return STK_ARRAY;
    case TY_TUPLE:
        return STK_TUPLE;
    case TY_FN:
        return STK_FN;
    case TY_DYN:
        switch ((DynKind)(t->aux & 3)) {
        case DYN_REF: return STK_DYN_REF;
        case DYN_MUT: return STK_DYN_MUT;
        case DYN_OWN: return STK_DYN_OWN;
        default: return STK_DYN_REF;
        }
    case TY_PARAM:
        return STK_PARAM;
    case TY_VEC:
        if (t->elem && t->elem->kind == TY_PRIM &&
            (t->elem->prim == P_F32 || t->elem->prim == P_F64))
            return STK_FLOAT;
        return STK_INT;
    case TY_MASK:
        return STK_BOOL;
    case TY_ADT:
        fl = (h && h->flags && t->decl) ? h->flags(h->self, t->decl, from) : 0;
        if (fl & ADF_HELD)
            return STK_HELD;
        if (fl & ADF_ENUM) {
            uint32_t nv = (h && h->nvariants && t->decl)
                ? h->nvariants(h->self, t->decl) : 0;
            uint32_t v;

            for (v = 0; v < nv; v++)
                if (h->variant_nfields &&
                    h->variant_nfields(h->self, t, v) != 0)
                    return STK_ENUM;
            return STK_PLAIN_ENUM;
        }
        if (fl & ADF_UNION)
            return STK_UNION;
        return STK_STRUCT;
    case TY_CONST:
        return ty_ss_kind(t->elem, h, from);
    default:
        return STK_VOID;
    }
}

static const Type *ty_ss_norm(SirTy t) {
    const Type *ty = ty_prune((const Type *)t);

    while (ty && ty->kind == TY_CONST && ty->elem)
        ty = ty_prune(ty->elem);
    return ty;
}

static SirTyKind tyv_ss_kind(void *cx, SirTy t) {
    TySs *c = cx;

    return ty_ss_kind(ty_ss_norm(t), c ? c->host : NULL, NULL);
}

static uint32_t tyv_ss_nargs(void *cx, SirTy t) {
    const Type *ty = ty_ss_norm(t);

    (void)cx;
    if (!ty)
        return 0;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY:
        return ty->elem ? 1u : 0u;
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        return ty->n;
    case TY_FN:
        return ty->n + 1u;
    default:
        return 0;
    }
}

static SirTy tyv_ss_arg(void *cx, SirTy t, uint32_t i) {
    const Type *ty = ty_ss_norm(t);

    (void)cx;
    if (!ty)
        return NULL;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY:
        return i == 0 ? (SirTy)ty->elem : NULL;
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        return (i < ty->n && ty->kids) ? (SirTy)ty->kids[i] : NULL;
    case TY_FN:
        if (i < ty->n)
            return ty->kids ? (SirTy)ty->kids[i] : NULL;
        if (i == ty->n)
            return (SirTy)ty->elem;
        return NULL;
    default:
        return NULL;
    }
}

static uint32_t tyv_ss_nfields(void *cx, SirTy t) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->host || !c->host->nfields || !ty || ty->kind != TY_ADT)
        return 0;
    return c->host->nfields(c->host->self, ty);
}

static SirTy tyv_ss_field(void *cx, SirTy t, uint32_t i) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->host || !c->host->field || !ty || ty->kind != TY_ADT)
        return NULL;
    return (SirTy)c->host->field(c->host->self, ty, i);
}

static uint32_t tyv_ss_nvariants(void *cx, SirTy t) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->host || !c->host->nvariants || !ty || ty->kind != TY_ADT ||
        !ty->decl)
        return 0;
    return c->host->nvariants(c->host->self, ty->decl);
}

static uint32_t tyv_ss_nvfields(void *cx, SirTy t, uint32_t v) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->host || !c->host->variant_nfields || !ty ||
        ty->kind != TY_ADT)
        return 0;
    return c->host->variant_nfields(c->host->self, ty, v);
}

static SirTy tyv_ss_vfield(void *cx, SirTy t, uint32_t v, uint32_t i) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->host || !c->host->variant_field || !ty ||
        ty->kind != TY_ADT)
        return NULL;
    return (SirTy)c->host->variant_field(c->host->self, ty, v, i);
}

static bool tyv_ss_gc(void *cx, SirTy t) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);

    if (!c || !c->tc || !ty)
        return false;
    return ty_is_gc_carrying(c->tc, ty);
}

static const char *tyv_ss_head(void *cx, SirTy t) {
    TySs *c = cx;
    const Type *ty = ty_ss_norm(t);
    Sym s;

    if (!c || !c->host || !c->host->name || !ty || ty->kind != TY_ADT ||
        !ty->decl)
        return NULL;
    s = c->host->name(c->host->self, ty->decl);
    if (!s)
        return NULL;
    return ss_sym_text(c->ccx, c->g, s);
}

static uint8_t tyv_ss_dyn_bounds(void *cx, SirTy t) {
    const Type *ty = ty_ss_norm(t);

    (void)cx;
    if (!ty || ty->kind != TY_DYN)
        return 0;
    return (uint8_t)((ty->aux >> 2) & 3u);
}

static bool ss_ts_eval(TySs *c, const Type *t, bool want_sync,
                       const char **reason);

/* Direct explicit `unsafe implement Send`/`Sync` lookup: the same candidate
 * match the generics stage's req_resolve performs after req_builtin, without recursing
 * through the hook this file installs. A bare type parameter also reads
 * the body environment (an assumed `where Send(T)`). */
static bool ss_explicit_direct(TySs *c, SirTy t, bool want_sync) {
    GenCtx *g = c ? c->g : NULL;
    PreludeReq k = want_sync ? PR_SYNC : PR_SEND;
    ReqId r;
    SatList cands;
    const Type *ty;
    uint32_t i;

    if (!g || !t)
        return false;
    r = req_known(g, k);
    if (!r)
        return false;
    ty = ty_ss_norm(t);
    if (!ty)
        return false;
    if (ty->kind == TY_PARAM) {
        const Env *e = gen_env(g);
        const Type *arg = ty;
        Resolution res;

        if (!e)
            return false;
        res = req_resolve(g, e, r, &arg, 1, RM_QUERY);
        return res.kind == RES_FOUND || res.kind == RES_ASSUMED ||
               res.kind == RES_BUILTIN;
    }
    cands = sattab_candidates(g, r, ty);
    for (i = 0; i < cands.n; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);
        Subst sb;
        bool ok = true;
        uint32_t w;

        if (!s || !s->nargs || !s->args || !s->args[0])
            continue;
        subst_init(&sb, g->ar);
        if (!ty_match(g->tc, s->args[0], ty, s->def, &sb))
            continue;
        /* An explicit blanket implementation `Send(Vec(T)) where Send(T)`
           carries its condition in `where`: match the outer shape only when
           every Send/Sync prerequisite also holds for the instantiated
           argument, so `Vec(ptr(T))` is not made Send by the generic line. */
        for (w = 0; w < s->gen.nwhere && ok; w++) {
            const Pred *p = &s->gen.where[w];
            PreludeReq pk = req_prelude_of(g, p->req);
            uint32_t j;

            if (pk != PR_SEND && pk != PR_SYNC)
                continue;
            for (j = 0; j < p->nargs; j++) {
                const Type *a = p->args[j]
                    ? ty_apply(g->tc, p->args[j], &sb) : NULL;

                if (!a || !ss_ts_eval(c, a, pk == PR_SYNC, NULL)) {
                    ok = false;
                    break;
                }
            }
        }
        if (ok)
            return true;
    }
    return false;
}

static bool tyv_ss_explicit(void *cx, SirTy t, bool want_sync) {
    return ss_explicit_direct(cx, t, want_sync);
}

static bool ss_ts_eval(TySs *base, const Type *t, bool want_sync,
                       const char **reason) {
    SsOps ops;
    SsEv ev;
    const Type *nt;
    uint32_t i;
    bool ok;

    if (reason)
        *reason = NULL;
    if (!base || !t) {
        if (reason)
            *reason = R_UNKNOWN;
        return false;
    }
    nt = ty_ss_norm(t);
    for (i = 0; i < base->depth; i++)
        if (base->stack[i] == nt)
            return true;               /* recursive type structure */
    if (nt && base->depth < (uint32_t)(sizeof base->stack / sizeof base->stack[0]))
        base->stack[base->depth++] = nt;
    memset(&ops, 0, sizeof ops);
    memset(&ev, 0, sizeof ev);
    ops.cx = base;
    ops.kind = tyv_ss_kind;
    ops.nargs = tyv_ss_nargs;
    ops.arg = tyv_ss_arg;
    ops.nfields = tyv_ss_nfields;
    ops.field = tyv_ss_field;
    ops.nvariants = tyv_ss_nvariants;
    ops.nvfields = tyv_ss_nvfields;
    ops.vfield = tyv_ss_vfield;
    ops.gc_carrying = tyv_ss_gc;
    ops.head_name = tyv_ss_head;
    ops.dyn_bounds = tyv_ss_dyn_bounds;
    ops.explicit_sat = tyv_ss_explicit;
    ev.op = &ops;
    ev.reason = reason;
    ok = ss_eval(&ev, (SirTy)t, want_sync);
    if (nt && base->depth > 0)
        base->depth--;
    if (!ok) {
        if (reason && !*reason)
            *reason = R_UNKNOWN;
        return false;
    }
    return true;
}

static CheckCx *ss_gen_cx(CheckCx *cx, GenCtx **gout, TyCtx **tc_out) {
    GenCtx *g = NULL;
    TyCtx *tc = NULL;

    if (cx) {
        g = cx->gen;
        if (!g && cx->sema)
            g = gen_ctx(cx->sema);
        tc = cx->tc;
        if (!tc && g)
            tc = g->tc;
    }
    if (gout)
        *gout = g;
    if (tc_out)
        *tc_out = tc;
    return cx;
}

static bool ss_type_eval(CheckCx *cx, const Type *t, bool want_sync,
                         const char **reason) {
    GenCtx *g = NULL;
    TyCtx *tc = NULL;
    TySs c;

    if (reason)
        *reason = NULL;
    ss_gen_cx(cx, &g, &tc);
    if (!tc || !t) {
        if (reason)
            *reason = R_UNKNOWN;
        return false;
    }
    memset(&c, 0, sizeof c);
    c.ccx = cx;
    c.tc = tc;
    c.g = g;
    c.host = tyctx_host(tc);
    return ss_ts_eval(&c, t, want_sync, reason);
}

/* Ask the generics stage's req_resolve as well (the where-environment and explicit table
 * path); used from the exported predicates. */
static bool ss_req_resolve_holds(CheckCx *cx, const Type *t, bool want_sync) {
    GenCtx *g = NULL;
    TyCtx *tc = NULL;
    ReqId r;
    Resolution res;
    const Env *e;
    const Type *arg;

    ss_gen_cx(cx, &g, &tc);
    if (!g || !tc || !t)
        return false;
    r = req_known(g, want_sync ? PR_SYNC : PR_SEND);
    if (!r)
        return false;
    e = gen_env(g);
    arg = ty_prune(t);
    res = req_resolve(g, e, r, &arg, 1, RM_QUERY);
    return res.kind == RES_FOUND || res.kind == RES_ASSUMED;
}

bool sendsync_is_send(CheckCx *cx, const Type *t, const char **reason) {
    if (ss_type_eval(cx, t, false, reason))
        return true;
    if (ss_req_resolve_holds(cx, t, false))
        return true;
    if (reason && !*reason)
        *reason = R_UNKNOWN;
    return false;
}

bool sendsync_is_sync(CheckCx *cx, const Type *t, const char **reason) {
    if (ss_type_eval(cx, t, true, reason))
        return true;
    if (ss_req_resolve_holds(cx, t, true))
        return true;
    if (reason && !*reason)
        *reason = R_UNKNOWN;
    return false;
}

/* ---- generics GenHooks registration ---- */

static bool ss_gen_hook(void *ud, const Type *t, uint32_t prelude_req) {
    CheckCx *cx = ud;
    const char *reason = NULL;
    bool want_sync = prelude_req == (uint32_t)PR_SYNC;

    if (prelude_req != (uint32_t)PR_SEND && prelude_req != (uint32_t)PR_SYNC)
        return false;
    return ss_type_eval(cx, t, want_sync, &reason);
}

void check_register_gen_hooks(CheckCx *cx) {
    GenCtx *g;
    GenHooks *h;
    Arena *ar;

    if (!cx)
        return;
    g = cx->gen;
    if (!g && cx->sema)
        g = gen_ctx(cx->sema);
    if (!g)
        return;
    cx->gen = g;
    if (!cx->tc)
        cx->tc = g->tc;
    ar = g->ar ? g->ar : (cx->sema ? cx->sema->arena : NULL);
    h = ar ? (GenHooks *)arena_alloc(ar, sizeof *h)
           : (GenHooks *)xmalloc(sizeof *h);
    memset(h, 0, sizeof *h);
    h->ud = cx;
    h->send_sync = ss_gen_hook;
    gen_set_hooks(g, h);
    /* gen_set_hooks copies the struct; a heap allocation would leak when
     * the context has no arena (unit tests always supply one). */
    if (!ar)
        free(h);
}

/* ---- helpers for SIR checks ---- */

static const TyView *ss_body_tv(const SirBody *b) {
    return b ? b->tv : NULL;
}

bool ss_body_type_ok(CheckCx *cx, const SirBody *b, SirTy t, bool want_sync,
                     const char **reason) {
    const TyView *tv = ss_body_tv(b);

    if (tv)
        return want_sync ? ss_tv_is_sync(tv, t, reason)
                         : ss_tv_is_send(tv, t, reason);
    return ss_type_eval(cx, (const Type *)t, want_sync, reason);
}

bool ss_body_head_is(CheckCx *cx, const SirBody *b, SirTy t, const char *name) {
    const TyView *tv = ss_body_tv(b);

    (void)cx;
    if (tv)
        return ss_tv_head_is(tv, t, name);
    return false;
}

void ss_body_format_type(CheckCx *cx, const SirBody *b, SirTy t, char *buf,
                         size_t cap) {
    const TyView *tv = ss_body_tv(b);

    if (!buf || !cap)
        return;
    if (tv) {
        ss_tv_format(tv, t, buf, cap);
        return;
    }
    if (cx && cx->tc && t) {
        ty_str_buf(cx->tc, (const Type *)t, buf, cap);
        return;
    }
    buf[0] = '\0';
}
