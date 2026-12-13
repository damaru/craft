#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "base/diag.h"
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
 * This pass must run after the declarations of a unit are elaborated and
 * before any function body: a body that so much as copies a value of the
 * cyclic type reaches `is_held` first.  sema_check_unit demands every item
 * type, calls this, and only then checks bodies. */

#define CYC_MAX 64

typedef struct Cyc {
    Tc *tc;
    const HirDef *root;                /* the declaration being checked */
    HirTy *root_ht;                    /* its field whose expansion is running */
    HirDef *root_field;                /* ... and the field definition, if any */
    const HirDef *stack[CYC_MAX];      /* declarations on the current path */
    uint32_t depth;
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

static bool walk(Cyc *c, const Type *t);

static bool walk_fields(Cyc *c, const Type *adt, const HirDef *d) {
    if (d->kind == DK_ENUM) {
        for (uint32_t i = 0; i < d->as.en.variants.n; i++) {
            HirDef *v = d->as.en.variants.v[i];

            for (uint32_t k = 0; v && v->kind == DK_VARIANT && k < v->as.variant.payload.n; k++) {
                HirTy *p = v->as.variant.payload.v[k];

                if (p && walk(c, inst_field(c->tc, adt, p->ty)))
                    return true;
            }
        }
        return false;
    }
    if (d->kind != DK_STRUCT && d->kind != DK_UNION)
        return false;                  /* a foreign (opaque) type stores no value here */
    for (uint32_t i = 0; i < d->as.agg.fields.n; i++) {
        HirDef *f = d->as.agg.fields.v[i];
        const Type *raw = NULL;

        if (!f || f->kind != DK_FIELD)
            continue;
        if (f->ty)
            raw = f->ty;
        else if (f->as.field.ty)
            raw = f->as.field.ty->ty;
        if (walk(c, inst_field(c->tc, adt, raw)))
            return true;
    }
    return false;
}

/* Does the value graph of `t` return to a declaration already on the path? */
static bool walk(Cyc *c, const Type *t) {
    const HirDef *d;

    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_ARRAY:
    case TY_VEC:
        return walk(c, t->elem);

    case TY_TUPLE:
        for (uint32_t i = 0; t->kids && i < t->n; i++)
            if (walk(c, t->kids[i]))
                return true;
        return false;

    case TY_ADT:
        d = t->decl;
        if (!d)
            return false;
        for (uint32_t i = 0; i < c->depth; i++)
            if (c->stack[i] == d)
                return true;           /* the same declaration, by value: infinite */
        if (c->depth == CYC_MAX)
            return true;               /* a bound that makes the check itself total */
        c->stack[c->depth++] = d;
        {
            bool hit = walk_fields(c, t, d);

            c->depth--;
            return hit;
        }

    default:
        /* TY_PRIM, TY_STR, TY_PTR, TY_CONST, TY_OWN, TY_GC, TY_REF, TY_MUT,
           TY_SLICE, TY_SLICE_MUT, TY_FN, TY_DYN, TY_MASK: a pointer, a borrow
           or no data, so the cycle is broken.  TY_PARAM: a leaf here (an
           instantiation is expanded where the argument is substituted).
           TY_ERR/TY_VAR: already failed or still open; nothing to follow. */
        return false;
    }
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

static void check_decl(Tc *tc, HirDef *d) {
    Cyc c;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION && d->kind != DK_ENUM))
        return;
    if (!d->ty || d->ty->kind == TY_ERR)
        return;
    memset(&c, 0, sizeof c);
    c.tc = tc;
    c.root = d;
    if (d->kind == DK_ENUM) {
        /* The instance with the declaration's own parameters as arguments:
           a cycle that appears at the declaration already is a cycle for every
           instantiation. */
        for (uint32_t i = 0; i < d->as.en.variants.n && !c.hit; i++) {
            HirDef *v = d->as.en.variants.v[i];

            for (uint32_t k = 0; v && v->kind == DK_VARIANT && k < v->as.variant.payload.n; k++) {
                HirTy *p = v->as.variant.payload.v[k];

                if (!p || !p->ty)
                    continue;
                c.root_ht = p;
                c.root_field = NULL;
                c.depth = 0;
                if (walk(&c, p->ty)) {
                    report(&c);
                    break;
                }
            }
        }
        return;
    }
    for (uint32_t i = 0; i < d->as.agg.fields.n && !c.hit; i++) {
        HirDef *f = d->as.agg.fields.v[i];

        if (!f || f->kind != DK_FIELD || !f->as.field.ty)
            continue;
        c.root_ht = f->as.field.ty;
        c.root_field = f;
        c.depth = 0;
        if (walk(&c, f->ty ? f->ty : f->as.field.ty->ty))
            report(&c);
    }
}

/* Runs over a unit's declarations and reports every by-value cycle once, at
   the field that opens it.  Returns the number of diagnostics added. */
int ty_cycle_check_unit(Tc *tc, HirUnit *u) {
    size_t before;
    const HirDefs *lists[2];

    if (!tc || !u)
        return 0;
    before = tc->diags ? diags_count(tc->diags, SEV_ERROR) : 0;
    lists[0] = &u->items;
    lists[1] = &u->hidden;
    for (int l = 0; l < 2; l++)
        for (uint32_t i = 0; i < lists[l]->n; i++)
            check_decl(tc, lists[l]->v[i]);
    if (tc->diags)
        return (int)(diags_count(tc->diags, SEV_ERROR) - before);
    return 0;
}
