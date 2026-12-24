/* GC-root and GC-safety pass (borrowck; spec/language.md §11.4, §9.5;
 * spec/memory.md §1; spec/borrow-checker.md §10.11; Q55; Q127;
 * compiler/docs/sir.md "Globals, GC and Send/Sync", invariant I3).
 *
 * `gcroots_run` checks one final SIR body after the unsafe and Send/Sync
 * passes:
 *
 *   E013 a `gc(T)` type whose payload needs a drop (an owner inside the
 *         collected heap: the collector runs no finalisers), anywhere in the
 *         body's local and global types; a `gc` closure literal that
 *         captures a value needing a drop; `gc.from_box(p)` with an owner
 *         payload; and an arena allocation (`Arena.alloc`, `alloc_slice`,
 *         `try_alloc`, `try_alloc_slice`) of a GC-carrying element type (the
 *         arena buffer is not traced);
 *   E320 an arena allocation of an element type that needs a drop (`own(T)`
 *         or a `Drop` type at any depth; no `reset` destructors run);
 *   E012 `free` applied to a `gc(T)` value (ST_FREE, or the `free`
 *         intrinsic with a `gc` argument);
 *   traced marking: `RV_BOX` whose pointee is GC-carrying is marked
 *         `traced = 1` (I3), so lower picks the traced allocation. The builder
 *         already marks box allocations; the pass makes the invariant hold
 *         for hand-built and elaborated SIR too.
 *
 * Arena allocation is identified by the qualified method spelling of the
 * library API (`Arena.alloc`, `Arena.try_alloc`, `Arena.alloc_slice`,
 * `Arena.try_alloc_slice`, spec/memory.md §1); the
 * element type is the method's instantiated type argument, or the pointee of
 * the destination `mut(a, T)` / `slice_mut(a, T)` return type. The element
 * is checked with the body's `TyView` predicates `needs_drop` and
 * `gc_carrying` (the §9.8 predicate; an abstract type parameter counts as
 * needing a drop unless `Copy`).
 *
 * SIR has no `traced` bit on ST_DROP or ST_FREE: only `SirRvalue.traced`
 * exists. The pass enforces I3 for the allocation site; the release site's
 * traced choice for lower is derived there from the type (`gc_carrying`). */

#include <stdint.h>
#include <string.h>

#include "check.h"

#include "base/codes.h"
#include "intern.h"
#include "own_int.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "syntax/ast.h"
#include "sir/intrin.h"
#include "sir/sir.h"
#include "sir/tyview.h"

/* ---- small helpers ---- */

typedef struct GcR {
    CheckCx *cx;
    const SirBody *b;
    const TyView *tv;
    int errs;
} GcR;

static Pos gr_pos(const SirOrigin *org, const SirBody *b) {
    if (org && (org->pos.file != 0 || org->pos.off != 0))
        return org->pos;
    return b ? b->pos : (Pos){ 0, 0 };
}

static SirTyKind gr_kind(const GcR *r, SirTy t) {
    if (!r || !r->tv || !r->tv->kind || !t)
        return STK_VOID;
    return r->tv->kind(r->tv->cx, t);
}

static bool gr_needs_drop(const GcR *r, SirTy t) {
    if (!r || !r->tv || !r->tv->needs_drop || !t)
        return false;
    return r->tv->needs_drop(r->tv->cx, t);
}

static bool gr_gc_carrying(const GcR *r, SirTy t) {
    if (!r || !r->tv || !r->tv->gc_carrying || !t)
        return false;
    return r->tv->gc_carrying(r->tv->cx, t);
}

static void gr_format(const GcR *r, SirTy t, char *buf, size_t cap) {
    FILE *f;
    size_t n;

    if (buf && cap)
        buf[0] = '\0';
    if (!r || !r->tv || !r->tv->print || !t || !buf || cap < 2)
        return;
    f = tmpfile();
    if (!f)
        return;
    r->tv->print(r->tv->cx, t, f);
    if (fflush(f) == 0 && fseek(f, 0, SEEK_SET) == 0) {
        n = fread(buf, 1, cap - 1, f);
        buf[n] = '\0';
    }
    fclose(f);
}

static void gr_report(GcR *r, unsigned code, Pos at, const char *fmt,
                      const char *a, const char *b) {
    if (!r || !r->cx || !r->cx->diags)
        return;
    (void)diag_add(r->cx->diags, SEV_ERROR, code, at, fmt, a ? a : "",
                   b ? b : "");
    r->errs++;
}

/* ---- type scan: gc(T) payloads ---- */

#define GR_MAX_DEPTH 96

static void gr_scan_type(GcR *r, SirTy t, Pos at, SirTy *stack,
                         uint32_t depth) {
    const TyView *tv = r ? r->tv : NULL;
    SirTyKind k;
    uint32_t i, n;

    if (!r || !tv || !t || depth >= GR_MAX_DEPTH)
        return;
    for (i = 0; i < depth; i++)
        if (stack[i] == t)
            return;
    stack[depth] = t;
    depth++;
    k = gr_kind(r, t);
    switch (k) {
    case STK_GC: {
        SirTy inner = tv->arg ? tv->arg(tv->cx, t, 0) : NULL;

        if (inner && gr_needs_drop(r, inner)) {
            char tybuf[160];

            gr_format(r, inner, tybuf, sizeof tybuf);
            gr_report(r, E_013, at,
                      "`gc(T)` may not contain a type that needs a drop: the payload type `%s`%s needs a release the collector never runs",
                      tybuf, "");
        }
        if (inner)
            gr_scan_type(r, inner, at, stack, depth);
        break;
    }
    case STK_OWN:
    case STK_REF:
    case STK_MUT:
    case STK_SLICE:
    case STK_SLICE_MUT:
    case STK_ARRAY:
    case STK_PTR:
    case STK_CLOSURE_REF:
    case STK_CLOSURE_MUT:
    case STK_CLOSURE_OWN:
    case STK_CLOSURE_GC:
        if (tv->arg)
            gr_scan_type(r, tv->arg(tv->cx, t, 0), at, stack, depth);
        break;
    case STK_TUPLE:
    case STK_FN:
        n = tv->nargs ? tv->nargs(tv->cx, t) : 0;
        for (i = 0; tv->arg && i < n; i++)
            gr_scan_type(r, tv->arg(tv->cx, t, i), at, stack, depth);
        break;
    case STK_STRUCT:
    case STK_UNION:
        n = tv->nfields ? tv->nfields(tv->cx, t) : 0;
        for (i = 0; tv->field && i < n; i++)
            gr_scan_type(r, tv->field(tv->cx, t, i), at, stack, depth);
        break;
    case STK_ENUM: {
        uint32_t v, nv = tv->nvariants ? tv->nvariants(tv->cx, t) : 0;

        for (v = 0; v < nv; v++) {
            uint32_t j, nf = tv->nvfields ? tv->nvfields(tv->cx, t, v) : 0;

            for (j = 0; tv->vfield && j < nf; j++)
                gr_scan_type(r, tv->vfield(tv->cx, t, v, j), at, stack,
                             depth);
        }
        break;
    }
    case STK_DYN_REF:
    case STK_DYN_MUT:
    case STK_DYN_OWN:
        n = tv->nargs ? tv->nargs(tv->cx, t) : 0;
        for (i = 0; tv->arg && i < n; i++)
            gr_scan_type(r, tv->arg(tv->cx, t, i), at, stack, depth);
        break;
    default:
        break;
    }
}

static void gr_check_type(GcR *r, SirTy t, Pos at) {
    SirTy stack[GR_MAX_DEPTH];

    if (!r || !r->tv || !t)
        return;
    memset(stack, 0, sizeof stack);
    gr_scan_type(r, t, at, stack, 0);
}

/* ---- operand and place types ---- */

static SirTy gr_op_type(const GcR *r, const SirOperand *op) {
    SirTy t = NULL;

    if (!r || !op)
        return NULL;
    if (op->ty)
        return op->ty;
    if ((op->kind == (uint8_t)SO_COPY || op->kind == (uint8_t)SO_MOVE) &&
        own_place_type(r->b, &op->place, &t))
        return t;
    return NULL;
}

/* Pointee element of a `mut(a, T)` / `slice_mut(a, T)` destination. */
static SirTy gr_unwrap_excl(const GcR *r, SirTy t) {
    const TyView *tv = r ? r->tv : NULL;
    uint32_t guard = 0;

    while (tv && tv->kind && tv->arg && t && guard++ < 4) {
        SirTyKind k = tv->kind(tv->cx, t);

        if (k == STK_MUT || k == STK_SLICE_MUT || k == STK_REF ||
            k == STK_SLICE)
            t = tv->arg(tv->cx, t, 0);
        else
            break;
    }
    return t;
}

/* ---- arena allocation call recognition ---- */

static const char *gr_sym(const CheckCx *cx, Sym s) {
    const Interner *in = NULL;
    const char *p;

    if (!s)
        return "";
    if (cx && cx->sema)
        in = cx->sema->in;
    else if (cx && cx->s)
        in = cx->s->in;
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p || !p[0])
        p = intern_str_any(s);
    return p ? p : "";
}

/* Qualified spelling `Arena.alloc` / `Arena.try_alloc` / `Arena.alloc_slice`
 * / `Arena.try_alloc_slice` of a call target.  Returns the method name or
 * NULL. */
static const char *gr_arena_method(const GcR *r, const SirCallee *cal) {
    const HirDef *d;
    const char *name, *head = NULL;

    if (!r || !cal || cal->kind != (uint8_t)CL_FN || !cal->def)
        return NULL;
    d = cal->def;
    name = gr_sym(r->cx, d->name);
    if (!name || (strcmp(name, "alloc") != 0 &&
                  strcmp(name, "alloc_slice") != 0 &&
                  strcmp(name, "try_alloc") != 0 &&
                  strcmp(name, "try_alloc_slice") != 0))
        return NULL;
    if (d->parent && d->parent->name &&
        (d->parent->kind == DK_STRUCT || d->parent->kind == DK_UNION ||
         d->parent->kind == DK_ENUM))
        head = gr_sym(r->cx, d->parent->name);
    else if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
             d->ast->a->kind == NK_TYPE_HEAD && d->ast->a->name)
        head = gr_sym(r->cx, d->ast->a->name);
    if (!head || strcmp(head, "Arena") != 0)
        return NULL;
    if (d->unit && d->unit->mod && d->unit->mod->root &&
        strcmp(d->unit->mod->root, "std") != 0) {
        const Module *m = d->unit->mod;

        if (!m->path || strstr(m->path, "std/arena") == NULL)
            return NULL;
    }
    return name;
}

static void gr_check_arena_call(GcR *r, const SirTerm *t, Pos at) {
    const SirCallee *cal = &t->u.call.callee;
    const char *method = gr_arena_method(r, cal);
    const TyView *tv = r ? r->tv : NULL;
    SirTy elem = NULL;

    if (!method || !tv)
        return;
    if (cal->ntargs > 0 && cal->targs && cal->targs[0])
        elem = cal->targs[0];
    if (!elem) {
        SirTy dty = NULL;

        if (own_place_type(r->b, &t->u.call.dest, &dty))
            elem = gr_unwrap_excl(r, dty);
    }
    if (!elem && (strcmp(method, "alloc") == 0 ||
                  strcmp(method, "try_alloc") == 0) &&
        t->u.call.nargs > 0 && t->u.call.args)
        elem = gr_op_type(r, &t->u.call.args[t->u.call.nargs - 1]);
    if (!elem)
        return;
    if (gr_needs_drop(r, elem)) {
        char tybuf[160];

        gr_format(r, elem, tybuf, sizeof tybuf);
        gr_report(r, E_320, at,
                  "arena allocation of type `%s` is not allowed: %s the type needs a drop and an arena runs no destructors",
                  tybuf, "");
    } else if (gr_gc_carrying(r, elem)) {
        char tybuf[160];

        gr_format(r, elem, tybuf, sizeof tybuf);
        gr_report(r, E_013, at,
                  "arena allocation of type `%s` is not allowed: %s the arena buffer is not traced by the collector",
                  tybuf, "");
    }
}

/* ---- statements and terminators ---- */

static bool gr_is_gc_type(const GcR *r, SirTy t) {
    SirTyKind k = gr_kind(r, t);

    return k == STK_GC || k == STK_CLOSURE_GC;
}

static void gr_check_free_place(GcR *r, const SirPlace *p, Pos at) {
    SirTy ty = NULL;

    if (!own_place_type(r->b, p, &ty))
        return;
    if (gr_is_gc_type(r, ty))
        gr_report(r, E_012, at,
                  "free applied to a `gc` value: %s%s gc values are never freed",
                  "", "");
}

static void gr_check_free_operand(GcR *r, const SirOperand *op, Pos at) {
    SirTy ty = gr_op_type(r, op);

    if (ty && gr_is_gc_type(r, ty))
        gr_report(r, E_012, at,
                  "free applied to a `gc` value: %s%s gc values are never freed",
                  "", "");
}

static void gr_check_closure(GcR *r, const SirRvalue *rv, Pos at) {
    if (!r || !rv || rv->kind != (uint8_t)RV_CLOSURE)
        return;
    if (gr_kind(r, rv->ty) != STK_CLOSURE_GC &&
        gr_kind(r, rv->ty) != STK_GC)
        return;
    for (uint32_t i = 0; rv->ops && i < rv->n; i++) {
        SirTy ty = gr_op_type(r, &rv->ops[i]);

        if (!ty || !gr_needs_drop(r, ty))
            continue;
        {
            char tybuf[160];

            gr_format(r, ty, tybuf, sizeof tybuf);
            gr_report(r, E_013, at,
                      "a `gc` closure may not capture a value that needs a drop: `%s`%s would never be released",
                      tybuf, "");
        }
    }
}

static void gr_check_box(GcR *r, SirRvalue *rv, Pos at) {
    const TyView *tv = r ? r->tv : NULL;
    SirTy pointee = NULL;

    if (!r || !rv || rv->kind != (uint8_t)RV_BOX || !tv)
        return;
    if (gr_kind(r, rv->ty) == STK_OWN && tv->arg)
        pointee = tv->arg(tv->cx, rv->ty, 0);
    if (!pointee && rv->ops && rv->n > 0)
        pointee = gr_op_type(r, &rv->ops[0]);
    if (pointee && gr_gc_carrying(r, pointee))
        rv->traced = 1;
    (void)at;
}

static void gr_scan_stmt(GcR *r, SirStmt *s) {
    Pos at;

    if (!r || !s)
        return;
    at = gr_pos(&s->org, r->b);
    switch (s->kind) {
    case ST_ASSIGN:
        gr_check_box(r, &s->u.assign.rv, at);
        gr_check_closure(r, &s->u.assign.rv, at);
        for (uint32_t i = 0; s->u.assign.rv.ops && i < s->u.assign.rv.n; i++) {
            const SirOperand *op = &s->u.assign.rv.ops[i];

            if (op->kind == (uint8_t)SO_CONST) {
                SirTy ty = gr_op_type(r, op);

                if (ty)
                    gr_check_type(r, ty, at);
            }
        }
        break;
    case ST_FREE:
        gr_check_free_place(r, &s->u.place, at);
        break;
    case ST_DROP:
    case ST_CONSUME:
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
    default:
        break;
    }
}

static void gr_scan_term(GcR *r, SirTerm *t) {
    Pos at;

    if (!r || !t)
        return;
    at = gr_pos(&t->org, r->b);
    switch (t->kind) {
    case TM_CALL: {
        const SirCallee *cal = &t->u.call.callee;

        if (cal->kind == (uint8_t)CL_INTRINSIC) {
            IntrinId id = (IntrinId)cal->intrinsic;

            if (id == IN_FREE && t->u.call.nargs > 0 && t->u.call.args)
                gr_check_free_operand(r, &t->u.call.args[0], at);
            else if (id == IN_GC_FROM_BOX && t->u.call.nargs > 0 &&
                     t->u.call.args) {
                SirTy ty = gr_op_type(r, &t->u.call.args[0]);

                if (ty && gr_kind(r, ty) == STK_OWN && r->tv->arg) {
                    SirTy inner = r->tv->arg(r->tv->cx, ty, 0);

                    if (inner && gr_needs_drop(r, inner)) {
                        char tybuf[160];

                        gr_format(r, inner, tybuf, sizeof tybuf);
                        gr_report(r, E_013, at,
                                  "`gc.from_box` may not move a type that needs a drop into the GC arena: `%s`%s would never be released",
                                  tybuf, "");
                    }
                }
            }
        }
        gr_check_arena_call(r, t, at);
        for (uint32_t i = 0; t->u.call.args && i < t->u.call.nargs; i++) {
            const SirOperand *op = &t->u.call.args[i];

            if (op->kind == (uint8_t)SO_CONST) {
                SirTy ty = gr_op_type(r, op);

                if (ty)
                    gr_check_type(r, ty, at);
            }
        }
        break;
    }
    case TM_SWITCH:
    case TM_TRAP:
        break;
    case TM_GOTO:
    case TM_RETURN:
    default:
        break;
    }
}

int gcroots_run(CheckCx *cx, const SirBody *b) {
    GcR r;
    SirBody *mb;
    uint32_t i, bi, si;

    if (!cx || !b)
        return 0;
    memset(&r, 0, sizeof r);
    r.cx = cx;
    r.b = b;
    r.tv = b->tv;
    if (!r.tv)
        return 0;

    for (i = 0; b->locals && i < b->nlocals; i++)
        gr_check_type(&r, b->locals[i].ty, b->locals[i].pos);
    for (i = 0; b->globals && i < b->nglobals; i++)
        gr_check_type(&r, b->globals[i].ty, b->globals[i].pos);

    mb = (SirBody *)(uintptr_t)b;
    for (bi = 0; mb->blocks && bi < mb->nblocks; bi++) {
        SirBlockData *bd = &mb->blocks[bi];

        for (si = 0; bd->stmt && si < bd->nstmt; si++)
            gr_scan_stmt(&r, &bd->stmt[si]);
        gr_scan_term(&r, &bd->term);
    }
    return r.errs;
}
