#include "sema/adt_host.h"

#include <string.h>

#include "sema/hir.h"
#include "sema/modules.h"
#include "syntax/ast.h"

/* Declaration answers over the resolved HIR. The raw field and payload types
   are the `Type` nodes that ty_elab/item_ty store on the declaration; this
   host only substitutes the ADT's arguments and filters void payloads. */

typedef struct AdtSelf { TyCtx *tc; } AdtSelf;


static bool decl_named(const AdtSelf *s, const HirDef *d, const char *want) {
    const char *n;

    if (!s->tc || !d->name)
        return false;
    n = tyctx_sym_str(s->tc, d->name);
    return n && strcmp(n, want) == 0;
}

static bool is_held(const AdtSelf *s, const HirDef *d) {
    const char *root;

    if (d->kind != DK_STRUCT || !d->unit || !d->unit->mod)
        return false;
    root = d->unit->mod->root;
    return root && strcmp(root, "prelude") == 0 && decl_named(s, d, "Held");
}

static bool mod_is_dyn(const HirUnit *u) {
    const char *rel;
    const char *base;

    if (!unit_in_std_dir(u))
        return false;
    rel = u->mod->rel;
    if (!rel)
        return false;
    base = strrchr(rel, '/');
    base = base ? base + 1 : rel;
    return strcmp(base, "dyn.craft") == 0;
}

static bool is_gc_carrying(const AdtSelf *s, const HirDef *d) {
    if (!mod_is_dyn(d->unit))
        return false;
    return decl_named(s, d, "Dyn") || decl_named(s, d, "DynList") ||
           decl_named(s, d, "DynMap") || decl_named(s, d, "DynFn") ||
           decl_named(s, d, "HostObj") || decl_named(s, d, "DynStr");
}

static bool is_has_drop(const AdtSelf *s, const HirDef *d) {
    const HirUnit *u;
    uint32_t i;

    if (!s || !d || !d->unit)
        return false;
    if (d->kind != DK_STRUCT && d->kind != DK_UNION && d->kind != DK_ENUM)
        return false;
    u = d->unit;
    for (i = 0; i < u->items.n; i++) {
        const HirDef *it = u->items.v[i];
        const HirDef *rq, *argd;

        if (!it || it->kind != DK_SATISFY)
            continue;
        rq = it->as.sat.req;
        if (!rq || !rq->unit || !rq->unit->provided ||
            !decl_named(s, rq, "Drop"))
            continue;
        if (it->as.sat.args.n < 1 || !it->as.sat.args.v[0])
            continue;
        argd = it->as.sat.args.v[0]->def;
        while (argd && argd->kind == DK_ALIAS && argd->as.alias.head)
            argd = argd->as.alias.head;
        if (argd == d)
            return true;
    }
    return false;
}

static uint32_t host_flags(void *self, const void *decl, const void *from_unit) {
    AdtSelf *s = self;
    const HirDef *d = decl;
    uint32_t flags = 0;
    uint32_t pragmas = 0;

    if (!d)
        return 0;
    switch (d->kind) {
    case DK_STRUCT:
        flags |= ADF_STRUCT;
        pragmas = d->as.agg.pragmas;
        break;
    case DK_UNION:
        flags |= ADF_UNION;
        pragmas = d->as.agg.pragmas;
        break;
    case DK_ENUM:
        flags |= ADF_ENUM;
        pragmas = d->as.en.pragmas;
        break;
    case DK_FOREIGN_TYPE:
        flags |= ADF_OPAQUE;
        break;
    default:
        break;
    }
    if (d->flags & DF_CINCLUDE)
        flags |= ADF_CINCLUDE;
    if (pragmas & (PR_NO_COPY | PR_MUST_CONSUME))
        flags |= ADF_NO_COPY;
    if ((pragmas & PR_NON_EXHAUSTIVE) && from_unit && from_unit != (const void *)d->unit)
        flags |= ADF_NONEXH_OUTSIDE;
    if (is_held(s, d))
        flags |= ADF_HELD;
    if (is_gc_carrying(s, d))
        flags |= ADF_GC_CARRYING;
    if (is_has_drop(s, d))
        flags |= ADF_HAS_DROP;
    return flags;
}

static Sym host_name(void *self, const void *decl) {
    const HirDef *d = decl;

    (void)self;
    return d ? d->name : 0;
}

static const Type *raw_field(const HirDef *f) {
    if (f->ty)
        return f->ty;
    if (f->kind == DK_FIELD && f->as.field.ty)
        return f->as.field.ty->ty;
    return NULL;
}

static const Type *raw_payload(const HirDef *v, uint32_t k) {
    HirTy *ht;

    if (!v || v->kind != DK_VARIANT || k >= v->as.variant.payload.n)
        return NULL;
    ht = v->as.variant.payload.v[k];
    return ht ? ht->ty : NULL;
}

static const Type *subst(AdtSelf *s, const Type *raw, const Type *adt) {
    TySubst sub;

    if (!raw || !adt || adt->kind != TY_ADT)
        return raw;
    memset(&sub, 0, sizeof sub);
    sub.types = adt->kids;
    sub.ntypes = adt->n;
    sub.rgs = adt->rgs;
    sub.nrgs = adt->nrg;
    sub.consts = adt->cargs;
    sub.nconsts = adt->nct;
    return ty_subst(s->tc, raw, &sub);
}

static bool is_void(const Type *t) {
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

static uint32_t host_nfields(void *self, const Type *adt) {
    const HirDef *d = adt ? adt->decl : NULL;

    (void)self;
    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return 0;
    return d->as.agg.fields.n;
}

static const Type *host_field(void *self, const Type *adt, uint32_t i) {
    AdtSelf *s = self;
    const HirDef *d = adt ? adt->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION) ||
        i >= d->as.agg.fields.n)
        return NULL;
    return subst(s, raw_field(d->as.agg.fields.v[i]), adt);
}

static Sym host_field_name(void *self, const void *decl, uint32_t i) {
    const HirDef *d = decl;

    (void)self;
    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION) ||
        i >= d->as.agg.fields.n)
        return 0;
    return d->as.agg.fields.v[i]->name;
}

static uint32_t host_nvariants(void *self, const void *decl) {
    const HirDef *d = decl;

    (void)self;
    if (!d || d->kind != DK_ENUM)
        return 0;
    return d->as.en.variants.n;
}

static Sym host_variant_name(void *self, const void *decl, uint32_t v) {
    const HirDef *d = decl;

    (void)self;
    if (!d || d->kind != DK_ENUM || v >= d->as.en.variants.n)
        return 0;
    return d->as.en.variants.v[v]->name;
}

static uint32_t host_variant_nfields(void *self, const Type *adt, uint32_t v) {
    AdtSelf *s = self;
    const HirDef *d = adt ? adt->decl : NULL;
    const HirDef *var;
    uint32_t n = 0;

    if (!d || d->kind != DK_ENUM || v >= d->as.en.variants.n)
        return 0;
    var = d->as.en.variants.v[v];
    for (uint32_t k = 0; k < var->as.variant.payload.n; k++)
        if (!is_void(subst(s, raw_payload(var, k), adt)))
            n++;
    return n;
}

static const Type *host_variant_field(void *self, const Type *adt, uint32_t v,
                                      uint32_t i) {
    AdtSelf *s = self;
    const HirDef *d = adt ? adt->decl : NULL;
    const HirDef *var;
    uint32_t n = 0;

    if (!d || d->kind != DK_ENUM || v >= d->as.en.variants.n)
        return NULL;
    var = d->as.en.variants.v[v];
    for (uint32_t k = 0; k < var->as.variant.payload.n; k++) {
        const Type *t = subst(s, raw_payload(var, k), adt);

        if (is_void(t))
            continue;
        if (n == i)
            return t;
        n++;
    }
    return NULL;
}

static const Type *host_enum_underlying(void *self, const void *decl) {
    const HirDef *d = decl;

    (void)self;
    if (!d || d->kind != DK_ENUM || !d->as.en.underlying)
        return NULL;
    return d->as.en.underlying->ty;
}

static bool host_variant_disc(void *self, const void *decl, uint32_t v,
                              uint64_t *bits) {
    const HirDef *d = decl;
    const HirDef *var;

    (void)self;
    if (!d || d->kind != DK_ENUM || v >= d->as.en.variants.n)
        return false;
    var = d->as.en.variants.v[v];
    if (!var->as.variant.has_disc)
        return false;
    *bits = var->as.variant.disc;
    return true;
}
static uint32_t host_pragmas(void *self, const void *decl) {
    const HirDef *d = decl;
    uint32_t p;

    (void)self;
    if (!d)
        return 0;
    if (d->kind == DK_STRUCT || d->kind == DK_UNION)
        p = d->as.agg.pragmas;
    else if (d->kind == DK_ENUM)
        p = d->as.en.pragmas;
    else
        return 0;
    return p & (PR_PACKED | PR_ALIGN);
}

static uint64_t host_align(void *self, const void *decl) {
    const HirDef *d = decl;

    (void)self;
    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return 0;
    return d->as.agg.align;
}


/* The declared name of the parameter TY_PARAM/CONST_PARAM `idx` belongs to.
   typeck keys a parameter by its own declaration (decl is DK_TPARAM/CPARAM/LPARAM
   and idx is unused); generics keys it by (owner declaration, position in the
   owner's Generics.params), so `decl` is the owner and `idx` selects the
   parameter. The owner's parameters live in the resolver's HIR where it builds them
   (aggregates, enum, alias, functions/methods) and otherwise in the source
   AST (requirements, protocol operations, implementations and source
   aliases), which is the same layout collect_gen.c / collect_req.c /
   collect_sat.c use. */
static Sym ast_gen_param_name(const Node *gen, uint32_t idx) {
    if (!gen || gen->kind != NK_GENERICS || idx >= gen->list.n)
        return 0;
    return gen->list.v[idx] ? gen->list.v[idx]->name : 0;
}

static bool ast_is_lifetime_param(const AdtSelf *a, const Node *p) {
    const Node *ty;
    const char *w;

    if (!p || p->kind != NK_PARAM || !p->a)
        return false;
    ty = p->a;
    if (ty->kind != NK_PATH || !ty->name || ty->list.n > 1)
        return false;
    w = a && a->tc ? tyctx_sym_str(a->tc, ty->name) : NULL;
    return w && strcmp(w, "lifetime") == 0;
}

/* Function/method parameters: a method's head parameters are in as.fn.gen,
   followed by the function's own DK_TPARAM/CPARAM/LPARAM entries in
   as.fn.params (collect_gen.c's layout). */
static Sym fn_param_name(const HirDef *d, uint32_t idx) {
    const HirDefs *hg = &d->as.fn.gen.params;
    uint32_t i, k = 0;

    if (idx < hg->n)
        return hg->v[idx] ? hg->v[idx]->name : 0;
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *p = d->as.fn.params.v[i];
        DefKind dk = p ? p->kind : DK_NONE;

        if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
            continue;
        if (hg->n + k == idx)
            return p->name;
        k++;
    }
    return 0;
}

/* A function AST's generic parameters are NK_GPARAM entries mixed with
   NK_PARAM entries in node->list; a lifetime parameter counts as one of them
   (collect_req.c's op_add_param). */
static Sym ast_fn_param_name(const AdtSelf *a, const Node *fn, uint32_t idx) {
    uint32_t i, k = 0;

    if (!fn || fn->kind != NK_FN)
        return 0;
    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];

        if (!p || (p->kind != NK_GPARAM && !ast_is_lifetime_param(a, p)))
            continue;
        if (k == idx)
            return p->name;
        k++;
    }
    return 0;
}

static Sym host_param_name(void *self, const void *decl, uint32_t idx) {
    const AdtSelf *a = self;
    const HirDef *d = decl;

    if (!d)
        return 0;
    switch (d->kind) {
    case DK_TPARAM:
    case DK_CPARAM:
    case DK_LPARAM:
        return d->name;
    case DK_STRUCT:
    case DK_UNION:
        if (idx < d->as.agg.gen.params.n && d->as.agg.gen.params.v[idx])
            return d->as.agg.gen.params.v[idx]->name;
        return d->ast ? ast_gen_param_name(d->ast->a, idx) : 0;
    case DK_ENUM:
        if (idx < d->as.en.gen.params.n && d->as.en.gen.params.v[idx])
            return d->as.en.gen.params.v[idx]->name;
        return d->ast ? ast_gen_param_name(d->ast->a, idx) : 0;
    case DK_ALIAS:
        if (idx < d->as.alias.gen.params.n && d->as.alias.gen.params.v[idx])
            return d->as.alias.gen.params.v[idx]->name;
        return d->ast ? ast_gen_param_name(d->ast->a, idx) : 0;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: {
        Sym n = fn_param_name(d, idx);

        if (n)
            return n;
        return d->ast ? ast_fn_param_name(a, d->ast, idx) : 0;
    }
    case DK_REQ:
        if (idx < d->as.req.gen.params.n && d->as.req.gen.params.v[idx])
            return d->as.req.gen.params.v[idx]->name;
        return d->ast ? ast_gen_param_name(d->ast->a, idx) : 0;
    case DK_REQ_OP:
        return ast_fn_param_name(a, d->ast, idx);
    case DK_SATISFY:
        if (idx < d->as.sat.gen.params.n && d->as.sat.gen.params.v[idx])
            return d->as.sat.gen.params.v[idx]->name;
        return d->ast ? ast_gen_param_name(d->ast->a, idx) : 0;
    case DK_LAW:
        if (idx < d->as.law.gen.params.n && d->as.law.gen.params.v[idx])
            return d->as.law.gen.params.v[idx]->name;
        return 0;
    default:
        return 0;
    }
}

/* The entry points are one table; what varies per context is `self`, which
   carries the TyCtx used for name spelling and substitution. A single
   process-wide self made the host a last-caller-wins singleton: building a
   second compilation rebound the first one's host to the new TyCtx, so a
   query on the first context spelled names through the second context's
   interner. Each context gets its own self and its own copy of the table,
   allocated in that context's arena and valid for its lifetime. */
static const TyHost host_kind = {
    .self = NULL,
    .flags = host_flags,
    .name = host_name,
    .nfields = host_nfields,
    .field = host_field,
    .field_name = host_field_name,
    .nvariants = host_nvariants,
    .variant_name = host_variant_name,
    .variant_nfields = host_variant_nfields,
    .variant_field = host_variant_field,
    .enum_underlying = host_enum_underlying,
    .variant_disc = host_variant_disc,
    .pragmas = host_pragmas,
    .align = host_align,
    .param_name = host_param_name,
};

const TyHost *adt_host(TyCtx *tc) {
    AdtSelf *self;
    TyHost *h;

    if (!tc)
        return NULL;
    self = arena_alloc(tyctx_arena(tc), sizeof *self);
    h = arena_alloc(tyctx_arena(tc), sizeof *h);
    self->tc = tc;
    *h = host_kind;
    h->self = self;
    return h;
}
