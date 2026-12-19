#include "sema/tc.h"

#include <string.h>

#include "base/base.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/map.h"
#include "sema/hir.h"

/* ST-H3 / SH-H3 / gemini 3.5b: a type that contains itself by value.
 *
 * spec/language.md Q190 gives the rule and the code: "a struct that contains
 * itself by value, directly or through other structs, enums, tuples or
 * arrays" is a compile error, and until §15.2 allocates a dedicated code it
 * uses E300.  An indirection breaks the cycle, because the field then stores a
 * pointer rather than the value: `ref`, `mut`, `own`, `gc`, `ptr`, the slices,
 * `str` and function types (a C function pointer).  Arrays do not break it at
 * any length - `[0]S` is not a recursive *size* problem (its layout is one
 * byte) but the type walkers still expand the element, `is_held` and
 * `adt_flags` recurse through `fields_all`, and `struct S { x: [0]S }` overflows
 * the stack exactly as `struct S { x: S }` does.
 *
 * A declaration that passes this check is not enough on its own: the type
 * walkers (`is_held` in adt_host.c, `adt_flags`/`adt_copy` in traits.c, the
 * layout computation) have no visited set, so a cyclic declaration that is
 * merely reported would still crash while the bodies of the same unit are
 * checked.  The offending field of the declaration is therefore typed as
 * `ty_err` - the same marker the rest of the checker uses for "this failed
 * quietly" - which makes the type graph finite again and lets every later walk
 * terminate.  The diagnostic is that one E300, not a stack trace.
 *
 * Generic instantiations are covered because the walk substitutes the ADT's
 * arguments into the declaration's field types: `struct W(T: type) { t: T }`
 * is finite on its own, and `struct S { w: W(S) }` is caught by expanding
 * W(S) to S.  A field that is only a type parameter is a leaf.
 *
 * The DFS is iterative with a heap-allocated stack and a memoized set of
 * verified-acyclic `Type` pointers, so deeply nested acyclic structs neither
 * trigger false E300s nor overflow the C call stack, and diamonds are checked
 * in linear time.
 *
 * This pass must run after the declarations of a unit are elaborated and
 * before any function body: a body that so much as copies a value of the
 * cyclic type reaches `is_held` first.  sema_check_unit demands every item
 * type, calls this, and only then checks bodies. */

typedef struct CycFrame {
    const Type *t;                     /* TY_ADT or TY_TUPLE being explored */
    const HirDef *d;                   /* ADT decl in `active`, or NULL for tuple */
    uint32_t i;                        /* field / tuple element / variant index */
    uint32_t k;                        /* variant payload index for DK_ENUM */
} CycFrame;

typedef struct Cyc {
    Tc *tc;
    const HirDef *root;                /* the declaration being checked */
    HirTy *root_ht;                    /* its field whose expansion is running */
    HirDef *root_field;                /* ... and the field definition, if any */
    CycFrame *frames;                  /* explicit DFS stack */
    size_t nframes;
    size_t cap;
    Map *active;                       /* const HirDef* -> (void*)1 on current path */
    Map *safe;                         /* const Type* -> (void*)1 proven acyclic */
    bool hit;
} Cyc;

/* The arguments of the instance `adt` substituted into a raw field type, the
   same substitution adt_host.c's `field()` performs. */
static const Type *inst_field(Tc *tc, const Type *adt, const Type *raw) {
    TySubst s;

    if (!raw || !adt || adt->kind != TY_ADT)
        return raw;
    memset(&s, 0, sizeof s);
    s.types = adt->kids;
    s.ntypes = adt->n;
    s.rgs = adt->rgs;
    s.nrgs = adt->nrg;
    s.consts = adt->cargs;
    s.nconsts = adt->nct;
    return ty_subst(tc->tctx, raw, &s);
}

static void push_frame(Cyc *c, const Type *t, const HirDef *d) {
    if (c->nframes == c->cap) {
        size_t ncap = base_cap_grow(c->cap, c->nframes + 1, sizeof *c->frames, "ty_cycle frames");

        c->frames = base_realloc_n(c->frames, ncap, sizeof *c->frames, "ty_cycle frames");
        c->cap = ncap;
    }
    c->frames[c->nframes].t = t;
    c->frames[c->nframes].d = d;
    c->frames[c->nframes].i = 0;
    c->frames[c->nframes].k = 0;
    c->nframes++;
    if (d)
        map_put(c->active, d, (void *)(uintptr_t)1);
}

static void clear_active(Cyc *c) {
    while (c->nframes > 0) {
        CycFrame *f = &c->frames[--c->nframes];

        if (f->d)
            map_del(c->active, f->d);
    }
}

/* Yield the next child Type of frame `f`, or NULL when exhausted. */
static const Type *next_child(Cyc *c, CycFrame *f) {
    const Type *t = f->t;
    const HirDef *d = f->d;

    if (!d) {
        if (f->i < t->n && t->kids)
            return t->kids[f->i++];
        return NULL;
    }
    if (d->kind == DK_ENUM) {
        while (f->i < d->as.en.variants.n) {
            HirDef *v = d->as.en.variants.v[f->i];

            while (v && v->kind == DK_VARIANT && f->k < v->as.variant.payload.n) {
                HirTy *p = v->as.variant.payload.v[f->k++];

                if (p && p->ty)
                    return inst_field(c->tc, t, p->ty);
            }
            f->i++;
            f->k = 0;
        }
        return NULL;
    }
    if (d->kind != DK_STRUCT && d->kind != DK_UNION)
        return NULL;                   /* a foreign (opaque) type stores no value here */
    while (f->i < d->as.agg.fields.n) {
        HirDef *fld = d->as.agg.fields.v[f->i++];
        const Type *raw = NULL;

        if (!fld || fld->kind != DK_FIELD)
            continue;
        if (fld->ty)
            raw = fld->ty;
        else if (fld->as.field.ty)
            raw = fld->as.field.ty->ty;
        if (raw)
            return inst_field(c->tc, t, raw);
    }
    return NULL;
}

/* Peels array/vec wrappers and checks if `t` should be pushed onto the DFS.
   Returns true if a cycle is immediately hit. */
static bool visit(Cyc *c, const Type *t) {
    for (;;) {
        t = ty_prune(t);
        if (!t)
            return false;
        if (t->kind == TY_ARRAY || t->kind == TY_VEC) {
            t = t->elem;
            continue;
        }
        break;
    }
    if (map_has(c->safe, t))
        return false;
    if (t->kind == TY_TUPLE) {
        if (t->kids && t->n > 0)
            push_frame(c, t, NULL);
        return false;
    }
    if (t->kind == TY_ADT) {
        const HirDef *d = t->decl;

        if (!d)
            return false;
        if (map_has(c->active, d))
            return true;               /* the same declaration, by value: infinite */
        push_frame(c, t, d);
        return false;
    }
    /* TY_PRIM, TY_STR, TY_PTR, TY_CONST, TY_OWN, TY_GC, TY_REF, TY_MUT,
       TY_SLICE, TY_SLICE_MUT, TY_FN, TY_DYN, TY_MASK: a pointer, a borrow
       or no data, so the cycle is broken.  TY_PARAM: a leaf here (an
       instantiation is expanded where the argument is substituted).
       TY_ERR/TY_VAR: already failed or still open; nothing to follow. */
    return false;
}

/* Does the value graph of `t` return to a declaration already on the path? */
static bool walk(Cyc *c, const Type *t) {
    if (visit(c, t)) {
        clear_active(c);
        return true;
    }
    while (c->nframes > 0) {
        CycFrame *top = &c->frames[c->nframes - 1];
        const Type *child = next_child(c, top);

        if (!child) {
            /* All children completed with no cycle reachable: memoize. */
            const Type *done_t = top->t;
            const HirDef *done_d = top->d;

            c->nframes--;
            if (done_d)
                map_del(c->active, done_d);
            map_put(c->safe, done_t, (void *)(uintptr_t)1);
            continue;
        }
        if (visit(c, child)) {
            clear_active(c);
            return true;
        }
    }
    return false;
}

static void report(Cyc *c) {
    const HirDef *d = c->root;
    const char *kind = d->kind == DK_ENUM ? "enum" : (d->kind == DK_UNION ? "union" : "struct");
    const char *name = tyctx_sym_str(c->tc->tctx, d->name);
    Pos at = c->root_ht ? c->root_ht->pos : d->pos;

    c->hit = true;
    if (c->tc->diags)
        diag_add(c->tc->diags, SEV_ERROR, E_300, at,
                 "%s '%s' contains itself by value; break the cycle with 'own', "
                 "'gc', 'ptr' or a borrow", kind, name);
    /* Keep the type graph finite: this field already failed, so the walkers
       see an error leaf instead of recursing through the declaration again. */
    if (c->root_ht)
        c->root_ht->ty = ty_err(c->tc->tctx);
    if (c->root_field)
        c->root_field->ty = ty_err(c->tc->tctx);
}

static void check_decl(Cyc *c, HirDef *d) {
    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION && d->kind != DK_ENUM))
        return;
    if (!d->ty || d->ty->kind == TY_ERR)
        return;
    c->root = d;
    c->root_ht = NULL;
    c->root_field = NULL;
    c->hit = false;
    if (d->kind == DK_ENUM) {
        /* The instance with the declaration's own parameters as arguments:
           a cycle that appears at the declaration already is a cycle for every
           instantiation. */
        for (uint32_t i = 0; i < d->as.en.variants.n && !c->hit; i++) {
            HirDef *v = d->as.en.variants.v[i];

            for (uint32_t k = 0; v && v->kind == DK_VARIANT && k < v->as.variant.payload.n; k++) {
                HirTy *p = v->as.variant.payload.v[k];

                if (!p || !p->ty)
                    continue;
                c->root_ht = p;
                c->root_field = NULL;
                if (walk(c, p->ty)) {
                    report(c);
                    break;
                }
            }
        }
        return;
    }
    for (uint32_t i = 0; i < d->as.agg.fields.n && !c->hit; i++) {
        HirDef *f = d->as.agg.fields.v[i];

        if (!f || f->kind != DK_FIELD || !f->as.field.ty)
            continue;
        c->root_ht = f->as.field.ty;
        c->root_field = f;
        if (walk(c, f->ty ? f->ty : f->as.field.ty->ty))
            report(c);
    }
}

/* Runs over a unit's declarations and reports every by-value cycle once, at
   the field that opens it.  Returns the number of diagnostics added. */
int ty_cycle_check_unit(Tc *tc, HirUnit *u) {
    Cyc c;
    size_t before;
    const HirDefs *lists[2];

    if (!tc || !u)
        return 0;
    before = tc->diags ? diags_count(tc->diags, SEV_ERROR) : 0;
    memset(&c, 0, sizeof c);
    c.tc = tc;
    c.active = map_new_ptr();
    c.safe = map_new_ptr();
    lists[0] = &u->items;
    lists[1] = &u->hidden;
    for (int l = 0; l < 2; l++)
        for (uint32_t i = 0; i < lists[l]->n; i++)
            check_decl(&c, lists[l]->v[i]);
    free(c.frames);
    map_free(c.active);
    map_free(c.safe);
    if (tc->diags)
        return (int)(diags_count(tc->diags, SEV_ERROR) - before);
    return 0;
}
