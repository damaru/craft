#include "meta_types.h"

#include <ctype.h>
#include <string.h>

#include "base/intern.h"
#include "ct_int.h"
#include "sema/hir.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "syntax/tok.h"
#include "token_int.h"

/* spec/lib/meta.md §5.1 and §5.2. `T: type` arguments arrive as CV_TYPE
 * (expand_call binds a DK_TPARAM to the syntax of the argument, and
 * interp_expr turns a type name in expression position into the same shape).
 * The value kinds are documented in meta_types.h; this file only builds
 * them. */

/* TypeKind variant order (§3). MK_ avoids the lexer's TK_* names. */
enum {
    MK_BOOL, MK_INT, MK_FLOAT, MK_CHAR, MK_STR, MK_ARRAY, MK_SLICE, MK_TUPLE,
    MK_PTR, MK_OWN, MK_GC, MK_REF, MK_MUT, MK_FN, MK_DYNREF, MK_DYNMUT,
    MK_DYNOWN, MK_STRUCT, MK_PLAIN_ENUM, MK_TAGGED_ENUM, MK_UNION,
    MK_OPAQUE, MK_PARAM
};

enum { PK_TYPE, PK_LIFETIME, PK_CONST };

static const HirDefs *gens_of(const HirDef *d) {
    if (!d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:  return &d->as.agg.gen.params;
    case DK_ENUM:   return &d->as.en.gen.params;
    case DK_ALIAS:  return &d->as.alias.gen.params;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: return &d->as.fn.gen.params;
    default:        return NULL;
    }
}

/* A generic declaration named without arguments (§5.5). */
static const HirDef *bare_generic(const HirTy *ht) {
    const HirDefs *ps;

    if (!ht || ht->kind != HT_NAME || !ht->def || ht->args.n)
        return NULL;
    ps = gens_of(ht->def);
    return ps && ps->n ? ht->def : NULL;
}

/* The std/meta declaration of NAME, for the result structure's `def` (member
 * access) and for TypeKind/ParamKind values. NULL when the front end could
 * not declare it (see the header comment of std/meta.craft). */
static bool is_meta_unit(const char *rel) {
    const char *p;

    if (!rel)
        return false;
    if (strcmp(rel, "meta.craft") == 0)
        return true;
    p = strstr(rel, "std/meta.craft");
    /* `include("../../std/meta.craft")` keeps the written path as the module's
       rel, so compare the tail, not just the canonical spelling. */
    return p && (p == rel || p[-1] == '/') && p[14] == 0;
}

HirDef *ct_meta_decl(Sema *s, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));

    for (uint32_t i = 0; i < s->nmods; i++) {
        Module *m = s->mods[i];
        HirDef *d = NULL;

        if (!m || !m->unit || !m->rel)
            continue;
        if (!is_meta_unit(m->rel))
            continue;
        /* A unit loaded from its interface keeps its public names in the
         * export scope, not in unit->items. */
        if (m->exp && m->exp->pub)
            d = scope_lookup(m->exp->pub, sym, 0, UINT32_MAX);
        if (!d)
            for (uint32_t k = 0; k < m->unit->items.n; k++)
                if (m->unit->items.v[k]->name == sym) {
                    d = m->unit->items.v[k];
                    break;
                }
        if (d)
            return d;
    }
    return NULL;
}

static const char *sym_text(Sema *s, Sym sym) {
    return sym ? intern_str(s->in, sym, NULL) : "";
}

/* spec/lib/meta.md §5.2: a structure query sees the unit as it stands when it
 * runs. For a query written directly in a body that is the query's own call
 * site; inside a `comptime fn` it is the outermost run-time call that ran the macro,
 * so a macro defined above a type may still reflect on that type. A type
 * declared below that point resolves now (the whole unit is indexed before
 * bodies are checked) but is "not yet declared" there, so the query is E607. */
static bool declared_later(CtCtx *cx, const CtCall *call, const HirDef *d) {
    Pos at = cx && cx->nframes > 0 ? cx->frames[0].call : call->pos;

    return d && cx->unit && d->unit == cx->unit && d->pos.file == at.file &&
           d->pos.off > at.off;
}

static int trap_later(CtCtx *cx, const CtCall *call, const char *who, const HirDef *d) {
    ct_trap(cx, 607, call->pos,
            "%s: '%s' is declared after this call; move the call below the declaration",
            who, sym_text(cx->sema, d->name));
    return 1;
}

static HirTy *hty_ty(Sema *s, Pos at, const Type *ty) {
    HirTy *ht = hty_new(s, HT_NAME, at);

    ht->ty = ty;
    return ht;
}

static CtVal *mk_enum(CtCtx *cx, const char *decl_name, uint32_t variant) {
    CtVal *v = ctv_new(cx, CV_ENUM);

    v->as.agg.def = ct_meta_decl(cx->sema, decl_name);
    v->as.agg.variant = variant;
    v->as.agg.n = 0;
    v->as.agg.v = NULL;
    return v;
}

static CtVal *mk_ident(CtCtx *cx, Sym name, Pos at) {
    Token *tk = arena_alloc(cx->sema->arena, sizeof *tk);
    Node *nd = arena_alloc(ast_arena(cx->sema->ast), sizeof *nd);

    memset(tk, 0, sizeof *tk);
    tk->kind = TK_IDENT;
    tk->sym = name;
    memset(nd, 0, sizeof *nd);
    nd->kind = NK_IDENT;
    nd->name = name;
    nd->span = (Span){ at.file, at.off, at.off };
    nd->org = 0;
    return ct_tok_new(cx, nd, (TokSlice){ tk, 1 }, PC_IDENT, 0, at);
}

static CtVal *mk_struct(CtCtx *cx, HirDef *def, uint32_t n) {
    CtVal *v = ctv_new(cx, CV_STRUCT);

    v->as.agg.def = def;
    v->as.agg.n = n;
    v->as.agg.v = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *v->as.agg.v);
    return v;
}

static CtVal *mk_slice(CtCtx *cx, uint32_t n) {
    CtVal *v = ctv_new(cx, CV_SLICE);

    v->as.arr.n = 0;
    v->as.arr.v = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *v->as.arr.v);
    return v;
}

static CtVal *mk_str_val(CtCtx *cx, const char *p, size_t n) {
    CtVal *v = ctv_new(cx, CV_STR);

    v->as.s.p = p;
    v->as.s.n = n;
    return v;
}

static CtVal *mk_int_val(CtCtx *cx, int64_t x, int bits, bool sgn) {
    return ctv_int(cx, x, bits, sgn);
}
/* value.h stores the element vectors as const; the arena memory is mutable
   and every value built here is fresh, so the writers use these. */
static CtVal *arr_at(CtVal *v, size_t i) {
    return (CtVal *)(void *)&v->as.arr.v[i];
}

static CtVal *agg_at(CtVal *v, size_t i) {
    return (CtVal *)(void *)&v->as.agg.v[i];
}
static int need_type(CtCtx *cx, const CtCall *call, size_t idx, const char *who,
                     const CtVal **out) {
    const CtVal *v = call->nargs > idx ? call->args[idx] : NULL;

    if (!v || v->k != CV_TYPE || !v->as.ty) {
        ct_trap(cx, 308, call->pos, "%s() needs a type argument", who);
        return 1;
    }
    *out = v;
    return 0;
}

/* Elaborate the syntax of the argument in the unit that made the call. An
 * abstract parameter is left as TY_PARAM: kind_of is total, the structure
 * queries below decide what to do with it. */
static int elaborate(CtCtx *cx, const CtVal *v, Tc **tcp, const Type **typ) {
    HirTy *ht = (HirTy *)v->as.ty;
    Tc *tc = tc_for_sema(cx->sema);
    HirUnit *u0;
    const Type *t;

    if (!tc || !tc->tctx) {
        ct_trap(cx, 606, (Pos){ 0, 0 }, "the type checker is not available");
        return 1;
    }
    u0 = tc->unit;
    tc->unit = cx->unit;
    t = ty_elab(tc, ht, TYOF_LOCAL);
    tc->unit = u0;
    if (!t)
        return 1;
    t = ty_prune(t);
    if (t->kind == TY_ERR || (t->flags & TF_HAS_ERR))
        return 1;
    *tcp = tc;
    *typ = t;
    return 0;
}

static bool enum_tagged(TyCtx *tc, const HirDef *decl, const Type *adt) {
    const TyHost *h = tyctx_host(tc);
    uint32_t n = 0;

    if (!h || !decl || decl->kind != DK_ENUM)
        return false;
    if (adt)
        n = h->nvariants(h->self, decl);
    else
        n = decl->as.en.variants.n;
    for (uint32_t v = 0; v < n; v++) {
        if (adt) {
            if (h->variant_nfields(h->self, adt, v) > 0)
                return true;
        } else if (v < decl->as.en.variants.n &&
                   decl->as.en.variants.v[v]->as.variant.payload.n > 0) {
            return true;
        }
    }
    return false;
}

static uint32_t kind_of_type(TyCtx *tc, const Type *t) {
    const TyHost *h;

    switch ((TyKind)t->kind) {
    case TY_PRIM:
        switch ((PrimKind)t->prim) {
        case P_BOOL: return MK_BOOL;
        case P_CHAR: return MK_CHAR;
        case P_F32:
        case P_F64:  return MK_FLOAT;
        case P_VOID: return MK_OPAQUE;
        default:     return MK_INT;
        }
    case TY_STR:       return MK_STR;
    case TY_PTR:
    case TY_CONST:     return MK_PTR;
    case TY_OWN:       return MK_OWN;
    case TY_GC:        return MK_GC;
    case TY_REF:       return MK_REF;
    case TY_MUT:       return MK_MUT;
    case TY_SLICE:
    case TY_SLICE_MUT: return MK_SLICE;
    case TY_ARRAY:
    case TY_VEC:
    case TY_MASK:      return MK_ARRAY;
    case TY_TUPLE:     return MK_TUPLE;
    case TY_FN:        return MK_FN;
    case TY_DYN:
        switch ((DynKind)(t->aux & 3)) {
        case DYN_REF: return MK_DYNREF;
        case DYN_MUT: return MK_DYNMUT;
        case DYN_OWN: return MK_DYNOWN;
        }
        return MK_DYNREF;
    case TY_PARAM:
    case TY_VAR:       return MK_PARAM;
    case TY_ADT: {
        const HirDef *d = t->decl;

        h = tyctx_host(tc);
        if (h && (h->flags(h->self, d, NULL) & ADF_OPAQUE))
            return MK_OPAQUE;
        if (!d)
            return MK_OPAQUE;
        switch (d->kind) {
        case DK_STRUCT: return MK_STRUCT;
        case DK_UNION:  return MK_UNION;
        case DK_ENUM:   return enum_tagged(tc, d, t) ? MK_TAGGED_ENUM : MK_PLAIN_ENUM;
        default:        return MK_OPAQUE;
        }
    }
    case TY_ERR:
    case TY_COUNT:
        return MK_OPAQUE;
    }
    return MK_OPAQUE;
}

static uint32_t kind_of_def(TyCtx *tc, const HirDef *d) {
    if (!d)
        return MK_OPAQUE;
    switch (d->kind) {
    case DK_STRUCT:       return MK_STRUCT;
    case DK_UNION:        return MK_UNION;
    case DK_ENUM:         return enum_tagged(tc, d, NULL) ? MK_TAGGED_ENUM : MK_PLAIN_ENUM;
    case DK_FOREIGN_TYPE: return MK_OPAQUE;
    case DK_TPARAM:       return MK_PARAM;
    default:              return MK_OPAQUE;
    }
}

/* ---- kind_of ---- */

static int bi_kind_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirDef *bare;
    Tc *tc;
    const Type *t;
    uint32_t kind;

    if (need_type(cx, call, 0, "kind_of", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    tc = tc_for_sema(cx->sema);
    if (!tc || !tc->tctx)
        return 1;
    bare = bare_generic((const HirTy *)v->as.ty);
    if (bare)
        kind = kind_of_def(tc->tctx, bare);
    else {
        if (elaborate(cx, v, &tc, &t))
            return 1;
        kind = kind_of_type(tc->tctx, t);
    }
    *out = *mk_enum(cx, "TypeKind", kind);
    return 0;
}

/* ---- type_name ---- */

/* item 3: a string view's lifetime is not part of its identity for a
 * dispatching macro, so `str(static)`, `str(_)` and `str(a)` all print as
 * `str`. Only a `str(` whose single argument is a lifetime name (an
 * identifier or `_`) is rewritten; `str` inside other constructors is
 * rewritten the same way (`ref(_, str)`), a name merely ending in `str`
 * (`mystr(a)`) is left alone. */
static size_t normalize_str_views(char *s, size_t n) {
    size_t r = 0, w = 0;

    while (r < n) {
        bool boundary = r == 0 || !(isalnum((unsigned char)s[r - 1]) || s[r - 1] == '_');

        if (boundary && r + 4 <= n && memcmp(s + r, "str(", 4) == 0) {
            size_t k = r + 4;

            while (k < n && (isalnum((unsigned char)s[k]) || s[k] == '_'))
                k++;
            if (k > r + 4 && k < n && s[k] == ')') {
                memcpy(s + w, "str", 3);
                w += 3;
                r = k + 1;
                continue;
            }
        }
        s[w++] = s[r++];
    }
    s[w] = '\0';
    return w;
}

static int bi_type_name(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirTy *ht;
    const HirDef *bare;
    Tc *tc;
    const Type *t;
    char *buf;
    size_t n;

    if (need_type(cx, call, 0, "type_name", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    ht = (const HirTy *)v->as.ty;
    bare = bare_generic(ht);
    if (bare) {
        const char *p = sym_text(cx->sema, bare->name);

        n = strlen(p);
        if (ct_step(cx, call->pos))
            return 1;
        buf = arena_alloc(cx->sema->arena, n + 1);
        memcpy(buf, p, n + 1);
        *out = *mk_str_val(cx, buf, n);
        return 0;
    }
    if (elaborate(cx, v, &tc, &t))
        return 1;
    n = ty_str_buf(tc->tctx, t, NULL, 0);
    if (ct_step(cx, call->pos))
        return 1;
    for (size_t i = 0; i < n / 64; i++)
        if (ct_step(cx, call->pos))
            return 1;
    buf = arena_alloc(cx->sema->arena, n + 1);
    ty_str_buf(tc->tctx, t, buf, n + 1);
    n = normalize_str_views(buf, n);
    *out = *mk_str_val(cx, buf, n);
    return 0;
}

/* ---- fields_of ---- */

static CtVal *field_value(CtCtx *cx, HirDef *fdef, const Type *ft, const HirTy *ht,
                          uint32_t idx, bool is_pub, Pos at) {
    CtVal *s = mk_struct(cx, ct_meta_decl(cx->sema, "Field"), 5);

    *agg_at(s, 0) = *mk_str_val(cx, sym_text(cx->sema, fdef->name),
                                strlen(sym_text(cx->sema, fdef->name)));
    *agg_at(s, 1) = *mk_ident(cx, fdef->name, at);
    agg_at(s, 2)->k = CV_TYPE;
    agg_at(s, 2)->as.ty = ht ? ht : hty_ty(cx->sema, at, ft);
    *agg_at(s, 3) = *mk_int_val(cx, (int64_t)idx, 64, false);
    *agg_at(s, 4) = *ctv_bool(cx, is_pub);
    return s;
}

static int fields_of_bare(CtCtx *cx, const HirDef *d, Pos at, CtVal *out) {
    CtVal *slice = mk_slice(cx, d->as.agg.fields.n);
    bool own = cx->unit == d->unit;

    for (uint32_t i = 0; i < d->as.agg.fields.n; i++) {
        HirDef *f = d->as.agg.fields.v[i];
        bool pub = (f->flags & DF_PUB) != 0;
        const HirTy *ht = f->as.field.ty;

        if (!own && !pub)
            continue;
        *arr_at(slice, slice->as.arr.n++) =
            *field_value(cx, f, ht ? ht->ty : NULL, ht, i, pub, at);
    }
    *out = *slice;
    return 0;
}

static int bi_fields_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirDef *bare;
    Tc *tc;
    const Type *t;
    const TyHost *h;
    const HirDef *d;
    CtVal *slice;
    bool own;

    if (need_type(cx, call, 0, "fields_of", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    bare = bare_generic((const HirTy *)v->as.ty);
    if (bare) {
        if (declared_later(cx, call, bare))
            return trap_later(cx, call, "fields_of", bare);
        if (bare->kind != DK_STRUCT && bare->kind != DK_UNION) {
            ct_trap(cx, 607, call->pos, "fields_of: '%s' is not a struct",
                    sym_text(cx->sema, bare->name));
            return 1;
        }
        return fields_of_bare(cx, bare, call->pos, out);
    }
    if (elaborate(cx, v, &tc, &t))
        return 1;
    if (t->kind != TY_ADT) {
        ct_trap(cx, 607, call->pos, "fields_of: the argument is not a struct");
        return 1;
    }
    d = t->decl;
    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION)) {
        ct_trap(cx, 607, call->pos, "fields_of: the argument is not a struct");
        return 1;
    }
    if (declared_later(cx, call, d))
        return trap_later(cx, call, "fields_of", d);
    h = tyctx_host(tc->tctx);
    if (!h)
        return 1;
    slice = mk_slice(cx, h->nfields(h->self, t));
    own = cx->unit == d->unit;
    for (uint32_t i = 0; i < h->nfields(h->self, t); i++) {
        HirDef *f = d->as.agg.fields.v[i];
        bool pub = (f->flags & DF_PUB) != 0;

        if (!own && !pub)
            continue;
        *arr_at(slice, slice->as.arr.n++) =
            *field_value(cx, f, h->field(h->self, t, i), NULL, i, pub, call->pos);
    }
    *out = *slice;
    return 0;
}

/* ---- variants_of ---- */

static void prim_width(TyCtx *tc, const Type *u, int *bits, bool *sgn) {
    *bits = 64;
    *sgn = false;
    if (u && u->kind == TY_PRIM) {
        *bits = (int)prim_bits_min((PrimKind)u->prim);
        *sgn = prim_is_signed((PrimKind)u->prim);
    }
    (void)tc;
}

static CtVal *variant_value(CtCtx *cx, const HirDef *en, uint32_t idx, HirDef *vdef,
                            const TyHost *h, const Type *adt, Pos at) {
    CtVal *s = mk_struct(cx, ct_meta_decl(cx->sema, "Variant"), 5);
    CtVal *payload;
    uint32_t np = h ? h->variant_nfields(h->self, adt, idx) : vdef->as.variant.payload.n;
    uint64_t disc = idx;
    int bits = 64;
    bool sgn = false;

    payload = mk_slice(cx, np);
    for (uint32_t i = 0; i < np; i++) {
        CtVal *e = ctv_new(cx, CV_TYPE);

        e->as.ty = h ? hty_ty(cx->sema, at, h->variant_field(h->self, adt, idx, i))
                     : vdef->as.variant.payload.v[i];
        *arr_at(payload, payload->as.arr.n++) = *e;
    }
    if (h) {
        const Type *u = h->enum_underlying(h->self, en);

        prim_width(NULL, u, &bits, &sgn);
        if (!h->variant_disc(h->self, en, idx, &disc))
            disc = idx;
    }
    *agg_at(s, 0) = *mk_str_val(cx, sym_text(cx->sema, vdef->name),
                                strlen(sym_text(cx->sema, vdef->name)));
    *agg_at(s, 1) = *mk_ident(cx, vdef->name, at);
    *agg_at(s, 2) = *mk_int_val(cx, (int64_t)idx, 64, false);
    *agg_at(s, 3) = *mk_int_val(cx, (int64_t)disc, bits, sgn);
    *agg_at(s, 4) = *payload;
    return s;
}

static int bi_variants_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirDef *bare;
    Tc *tc;
    const Type *t;
    const TyHost *h;
    const HirDef *d;
    CtVal *slice;

    if (need_type(cx, call, 0, "variants_of", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    bare = bare_generic((const HirTy *)v->as.ty);
    if (bare) {
        if (declared_later(cx, call, bare))
            return trap_later(cx, call, "variants_of", bare);
        if (bare->kind != DK_ENUM) {
            ct_trap(cx, 607, call->pos, "variants_of: '%s' is not an enum",
                    sym_text(cx->sema, bare->name));
            return 1;
        }
        slice = mk_slice(cx, bare->as.en.variants.n);
        for (uint32_t i = 0; i < bare->as.en.variants.n; i++)
            *arr_at(slice, slice->as.arr.n++) =
                *variant_value(cx, bare, i, bare->as.en.variants.v[i], NULL, NULL,
                               call->pos);
        *out = *slice;
        return 0;
    }
    if (elaborate(cx, v, &tc, &t))
        return 1;
    d = t->decl;
    if (t->kind != TY_ADT || !d || d->kind != DK_ENUM) {
        ct_trap(cx, 607, call->pos, "variants_of: the argument is not an enum");
        return 1;
    }
    if (declared_later(cx, call, d))
        return trap_later(cx, call, "variants_of", d);
    h = tyctx_host(tc->tctx);
    if (!h)
        return 1;
    slice = mk_slice(cx, h->nvariants(h->self, d));
    for (uint32_t i = 0; i < h->nvariants(h->self, d); i++)
        *arr_at(slice, slice->as.arr.n++) =
            *variant_value(cx, d, i, d->as.en.variants.v[i], h, t, call->pos);
    *out = *slice;
    return 0;
}

/* ---- underlying_of ---- */

static int underlying_val(CtCtx *cx, const HirDef *d, Pos at, CtVal *out) {
    Tc *tc = tc_for_sema(cx->sema);
    HirUnit *u0;
    const Type *u;
    HirTy *ht;

    if (!d || d->kind != DK_ENUM || !d->as.en.underlying) {
        ct_trap(cx, 607, at, "underlying_of: '%s' has no underlying type",
                d ? sym_text(cx->sema, d->name) : "?");
        return 1;
    }
    if (!tc || !tc->tctx)
        return 1;
    u0 = tc->unit;
    tc->unit = d->unit;
    u = d->as.en.underlying->ty;
    if (!u)
        u = ty_elab(tc, d->as.en.underlying, TYOF_LOCAL);
    tc->unit = u0;
    if (!u)
        return 1;
    ht = hty_ty(cx->sema, at, ty_prune(u));
    out->k = CV_TYPE;
    out->as.ty = ht;
    return 0;
}

static int bi_underlying_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirDef *bare;
    Tc *tc;
    const Type *t;

    if (need_type(cx, call, 0, "underlying_of", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    bare = bare_generic((const HirTy *)v->as.ty);
    if (bare) {
        if (declared_later(cx, call, bare))
            return trap_later(cx, call, "underlying_of", bare);
        return underlying_val(cx, bare, call->pos, out);
    }
    if (elaborate(cx, v, &tc, &t))
        return 1;
    if (t->kind != TY_ADT || !t->decl || ((const HirDef *)t->decl)->kind != DK_ENUM) {
        ct_trap(cx, 607, call->pos, "underlying_of: the argument is not an enum");
        return 1;
    }
    if (declared_later(cx, call, (const HirDef *)t->decl))
        return trap_later(cx, call, "underlying_of", (const HirDef *)t->decl);
    return underlying_val(cx, t->decl, call->pos, out);
}

/* ---- params_of ---- */

static uint32_t param_kind(DefKind k) {
    switch (k) {
    case DK_LPARAM: return PK_LIFETIME;
    case DK_CPARAM: return PK_CONST;
    default:        return PK_TYPE;
    }
}

static int bi_params_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    const HirTy *ht;
    const HirDef *d;
    const HirDefs *ps;
    CtVal *slice;
    Pos at = call->pos;

    if (need_type(cx, call, 0, "params_of", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    ht = (const HirTy *)v->as.ty;
    /* A concrete instantiation, a primitive or a non-generic declaration has
     * no parameters (§5.2). */
    d = ht && ht->kind == HT_NAME ? ht->def : NULL;
    if (declared_later(cx, call, d))
        return trap_later(cx, call, "params_of", d);
    ps = (d && ht->args.n == 0) ? gens_of(d) : NULL;
    if (!ps || ps->n == 0) {
        *out = *mk_slice(cx, 0);
        return 0;
    }
    slice = mk_slice(cx, ps->n);
    for (uint32_t i = 0; i < ps->n; i++) {
        HirDef *p = ps->v[i];
        CtVal *s = mk_struct(cx, ct_meta_decl(cx->sema, "Param"), 4);
        HirTy *sym_ht;
        const char *name = sym_text(cx->sema, p->name);

        *agg_at(s, 0) = *mk_str_val(cx, name, strlen(name));
        *agg_at(s, 1) = *mk_ident(cx, p->name, at);
        *agg_at(s, 2) = *mk_enum(cx, "ParamKind", param_kind(p->kind));
        /* Hidden identity: the declaring parameter, so uses_param compares
         * syntax by declaration and not by spelling. */
        agg_at(s, 3)->k = CV_TYPE;
        sym_ht = hty_new(cx->sema, HT_PARAM, at);
        sym_ht->def = p;
        agg_at(s, 3)->as.ty = sym_ht;
        *arr_at(slice, slice->as.arr.n++) = *s;
    }
    *out = *slice;
    return 0;
}

static int bi_type_params_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal all;
    CtVal *elems;
    uint32_t n = 0, i;

    if (bi_params_of(cx, call, &all))
        return 1;
    elems = arena_alloc(cx->sema->arena, (all.as.arr.n ? all.as.arr.n : 1) * sizeof *elems);
    for (i = 0; i < all.as.arr.n; i++) {
        const CtVal *s = &all.as.arr.v[i];

        if (s->k == CV_STRUCT && s->as.agg.n > 2 && s->as.agg.v[2].k == CV_ENUM &&
            s->as.agg.v[2].as.agg.variant == PK_TYPE)
            elems[n++] = *s;
    }
    out->k = CV_SLICE;
    out->as.arr.v = elems;
    out->as.arr.n = n;
    return 0;
}

/* implements(T, R): whether T implements the protocol named by the string R.
 * The name is resolved like a path at the compiling unit's definition site
 * (`error.Error` uses the module alias `error`), falling back to a unique
 * protocol of that simple name. The query asks the active implementation
 * host, then scans loaded source items for concrete implementations (an item
 * expansion runs before the generics tables cover the unit being built). */
static const HirDef *req_in_exp(const Module *m, Sym name) {
    const Exports *exp;
    HirDef *d;

    if (!m)
        return NULL;
    exp = m->exp;
    if (exp && exp->pub) {
        d = scope_member(exp->pub, name);
        if (d && d->kind == DK_REQ)
            return d;
    }
    if (m->unit) {
        d = m->unit->scope ? scope_member(m->unit->scope, name) : NULL;
        if (d && d->kind == DK_REQ)
            return d;
        for (uint32_t i = 0; i < m->unit->items.n; i++) {
            d = m->unit->items.v[i];
            if (d && d->kind == DK_REQ && d->name == name)
                return d;
        }
    }
    return NULL;
}

static const HirDef *req_in_unit(CtCtx *cx, HirUnit *u, const char *modname,
                                 Sym name) {
    HirDef *d;

    if (!u)
        return NULL;
    if (modname) {
        Sym asym = intern(cx->sema->in, modname, strlen(modname));

        d = u->scope ? scope_member(u->scope, asym) : NULL;
        if (d && d->kind == DK_MODULE) {
            const HirDef *r = req_in_exp(d->as.mod.mod, name);

            if (r)
                return r;
        }
        for (uint32_t i = 0; i < u->nimports; i++) {
            ImportRec *ir = &u->imports[i];

            if (ir->alias == asym && ir->mod) {
                const HirDef *r = req_in_exp(ir->mod, name);

                if (r)
                    return r;
            }
        }
        return NULL;
    }
    d = u->scope ? scope_member(u->scope, name) : NULL;
    if (d && d->kind == DK_REQ)
        return d;
    for (uint32_t i = 0; i < u->items.n; i++) {
        d = u->items.v[i];
        if (d && d->kind == DK_REQ && d->name == name)
            return d;
    }
    for (uint32_t i = 0; i < u->nimports; i++) {
        ImportRec *ir = &u->imports[i];

        if (!ir->alias && ir->mod) {
            const HirDef *r = req_in_exp(ir->mod, name);

            if (r)
                return r;
        }
    }
    return NULL;
}

static const HirDef *find_req(CtCtx *cx, const char *spec, size_t len) {
    const char *dot = NULL;
    char modname[128], rname[128];
    size_t mlen, rlen;
    HirDef *d;
    HirUnit *fnunit = cx->fn && cx->fn->unit ? cx->fn->unit : NULL;
    Sym name;

    for (size_t i = 0; i < len; i++)
        if (spec[i] == '.')
            dot = spec + i;
    if (dot) {
        mlen = (size_t)(dot - spec);
        if (mlen >= sizeof modname)
            mlen = sizeof modname - 1;
        memcpy(modname, spec, mlen);
        modname[mlen] = '\0';
        rlen = len - mlen - 1;
        if (rlen >= sizeof rname)
            rlen = sizeof rname - 1;
        memcpy(rname, dot + 1, rlen);
        rname[rlen] = '\0';
        name = intern(cx->sema->in, rname, rlen);
        if (fnunit && (d = (HirDef *)req_in_unit(cx, fnunit, modname, name)))
            return d;
        if (cx->unit && cx->unit != fnunit &&
            (d = (HirDef *)req_in_unit(cx, cx->unit, modname, name)))
            return d;
        return NULL;
    }
    if (len >= sizeof rname)
        len = sizeof rname - 1;
    memcpy(rname, spec, len);
    rname[len] = '\0';
    name = intern(cx->sema->in, rname, len);
    if (fnunit && (d = (HirDef *)req_in_unit(cx, fnunit, NULL, name)))
        return d;
    if (cx->unit && cx->unit != fnunit &&
        (d = (HirDef *)req_in_unit(cx, cx->unit, NULL, name)))
        return d;
    if (cx->sema && cx->sema->prelude) {
        d = scope_member(cx->sema->prelude, name);
        if (d && d->kind == DK_REQ)
            return d;
    }
    {
        const HirDef *hit = NULL;

        for (uint32_t i = 0; i < cx->sema->nmods; i++) {
            const HirDef *r = req_in_exp(cx->sema->mods[i], name);

            if (!r)
                continue;
            if (hit && hit != genh_canon_def(r))
                return NULL;
            hit = r;
        }
        return (HirDef *)hit;
    }
}

static bool sat_in_unit(Tc *tc, const HirDef *req, const Type *T, HirUnit *u) {
    if (!u)
        return false;
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *s = u->items.v[i];
        const Type *at;
        HirUnit *save;

        if (!s || s->kind != DK_SATISFY || !s->as.sat.req ||
            s->as.sat.gen.params.n != 0 || s->as.sat.args.n != 1)
            continue;
        if (genh_canon_def(s->as.sat.req) != genh_canon_def(req))
            continue;
        save = tc->unit;
        tc->unit = u;
        at = ty_elab(tc, (HirTy *)s->as.sat.args.v[0], TYOF_LOCAL);
        tc->unit = save;
        if (!at)
            continue;
        at = ty_prune(at);
        if (at && T && at->shape && at->shape == T->shape)
            return true;
        if (at && T && at == T)
            return true;
    }
    return false;
}

static int bi_satisfies(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *tv, *rv;
    const HirDef *req;
    Tc *tc;
    const Type *T;

    if (need_type(cx, call, 0, "implements", &tv))
        return 1;
    rv = call->nargs > 1 ? call->args[1] : NULL;
    if (!rv || rv->k != CV_STR) {
        ct_trap(cx, 308, call->pos, "implements() needs a protocol name (a str)");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    if (elaborate(cx, tv, &tc, &T))
        return 1;
    req = find_req(cx, rv->as.s.p, rv->as.s.n);
    if (!req) {
        *out = *ctv_bool(cx, false);
        return 0;
    }
    {
        const Type *args[1];
        const void *sat = NULL;
        SatResult r;

        args[0] = T;
        if (tc->sat && tc->sat->query) {
            r = tc->sat->query(tc->sat->self, tc->tctx, req, args, 1, NULL,
                               &sat);
            if (r == SAT_MATCH || r == SAT_STUCK) {
                *out = *ctv_bool(cx, true);
                return 0;
            }
            if (r == SAT_WHERE_FAILED) {
                *out = *ctv_bool(cx, false);
                return 0;
            }
        }
    }
    for (uint32_t i = 0; i < cx->sema->nmods; i++) {
        Module *m = cx->sema->mods[i];

        if (m && m->unit && sat_in_unit(tc, req, T, m->unit)) {
            *out = *ctv_bool(cx, true);
            return 0;
        }
    }
    if (cx->unit && sat_in_unit(tc, req, T, cx->unit)) {
        *out = *ctv_bool(cx, true);
        return 0;
    }
    *out = *ctv_bool(cx, false);
    return 0;
}

/* ---- uses_param ---- */

static bool hty_mentions(const HirTy *t, const HirDef *p, int d) {
    if (!t || d > 64)
        return false;
    if ((t->kind == HT_NAME || t->kind == HT_PARAM) && t->def == p)
        return true;
    for (uint32_t i = 0; i < t->args.n; i++)
        if (hty_mentions(t->args.v[i], p, d + 1))
            return true;
    return (!(t->args.n == 1 && t->args.v[0] == t->inner) &&
            hty_mentions(t->inner, p, d + 1)) ||
           hty_mentions(t->inner2, p, d + 1);
}

static int bi_uses_param(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *tv, *pv;
    const HirDef *p;
    const HirTy *ht;

    if (need_type(cx, call, 0, "uses_param", &tv))
        return 1;
    pv = call->nargs > 1 ? call->args[1] : NULL;
    if (!pv || pv->k != CV_STRUCT) {
        ct_trap(cx, 308, call->pos, "uses_param() needs a Param value");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    ht = (const HirTy *)tv->as.ty;
    p = NULL;
    if (pv->as.agg.n >= 4 && pv->as.agg.v[3].k == CV_TYPE && pv->as.agg.v[3].as.ty)
        p = pv->as.agg.v[3].as.ty->def;
    /* A value that is not a type parameter of this declaration, including a
     * phantom parameter, is false (§5.2). */
    *out = *ctv_bool(cx, p && hty_mentions(ht, p, 0));
    return 0;
}

/* offset_of(T, field): the byte offset of a declared field in the struct's
 * layout under the target model (spec/lib/meta.md §5.1). `hir_offset_of`
 * (ct/hir_layout.c) is the one implementation and records the Q146 layout
 * check on the unit that asked. The field argument is an `ident`
 * refinement, so it arrives as the argument's syntax token. */
static int field_name_of(const CtVal *v, Sym *out) {
    uint32_t n;

    if (!v || v->k != CV_TOKEN)
        return 1;
    if (v->as.tok.node && v->as.tok.node->kind == NK_IDENT) {
        *out = v->as.tok.node->name;
        return *out != 0 ? 0 : 1;
    }
    n = v->as.tok.toks.n;
    while (n && v->as.tok.toks.v[n - 1].kind == TK_EOF)
        n--;
    if (n == 1 && v->as.tok.toks.v[0].kind == TK_IDENT) {
        *out = v->as.tok.toks.v[0].sym;
        return *out != 0 ? 0 : 1;
    }
    return 1;
}

static int bi_offset_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *tv, *fv;
    const HirTy *ht;
    Sym field = 0;
    uint64_t off = 0;

    if (need_type(cx, call, 0, "offset_of", &tv))
        return 1;
    fv = call->nargs > 1 ? call->args[1] : NULL;
    if (field_name_of(fv, &field) != 0) {
        ct_trap(cx, 308, call->pos, "offset_of() needs a field name (an ident)");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    ht = (const HirTy *)tv->as.ty;
    if (ht->kind != HT_NAME && ht->kind != HT_PARAM && ht->kind != HT_TYPEOF &&
        ht->kind != HT_ERR && !ht->ty) {
        /* A tuple or constructor syntax with no name; let hir_offset_of
         * report it as "needs a struct type". */
    }
    if (hir_offset_of(cx->sema, cx->unit, call->pos, ht, field, &off))
        return 1;
    *out = *mk_int_val(cx, (int64_t)off, 64, false);
    return 0;
}

static int bi_fn_param_types(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    Tc *tc = NULL;
    const Type *t = NULL;
    CtVal *slice;

    if (need_type(cx, call, 0, "fn_param_types", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    if (elaborate(cx, v, &tc, &t))
        return 1;
    if (t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN || t->kind == TY_GC) &&
        t->elem && t->elem->kind == TY_FN)
        t = t->elem;
    if (!t || t->kind != TY_FN) {
        ct_trap(cx, 607, call->pos, "fn_param_types: the argument is not a function type");
        return 1;
    }
    slice = mk_slice(cx, t->n);
    for (uint32_t i = 0; i < t->n; i++) {
        CtVal *el = arr_at(slice, slice->as.arr.n++);
        el->k = CV_TYPE;
        el->as.ty = hty_ty(cx->sema, call->pos, t->kids[i]);
    }
    *out = *slice;
    return 0;
}

static int bi_fn_return_type(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    Tc *tc = NULL;
    const Type *t = NULL;
    const Type *ret;

    if (need_type(cx, call, 0, "fn_return_type", &v))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    if (elaborate(cx, v, &tc, &t))
        return 1;
    if (t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN || t->kind == TY_GC) &&
        t->elem && t->elem->kind == TY_FN)
        t = t->elem;
    if (!t || t->kind != TY_FN) {
        ct_trap(cx, 607, call->pos, "fn_return_type: the argument is not a function type");
        return 1;
    }
    ret = t->elem ? t->elem : ty_prim(tc->tctx, P_VOID);
    memset(out, 0, sizeof *out);
    out->k = CV_TYPE;
    out->as.ty = hty_ty(cx->sema, call->pos, ret);
    return 0;
}

void ct_register_meta_types(void) {
    (void)ct_register_intrinsic("std/meta", "kind_of", bi_kind_of);
    (void)ct_register_intrinsic("std/meta", "type_name", bi_type_name);
    (void)ct_register_intrinsic("std/meta", "fields_of", bi_fields_of);
    (void)ct_register_intrinsic("std/meta", "variants_of", bi_variants_of);
    (void)ct_register_intrinsic("std/meta", "underlying_of", bi_underlying_of);
    (void)ct_register_intrinsic("std/meta", "params_of", bi_params_of);
    (void)ct_register_intrinsic("std/meta", "type_params_of", bi_type_params_of);
    (void)ct_register_intrinsic("std/meta", "uses_param", bi_uses_param);
    (void)ct_register_intrinsic("std/meta", "implements", bi_satisfies);
    (void)ct_register_intrinsic("std/meta", "offset_of", bi_offset_of);
    (void)ct_register_intrinsic("std/meta", "fn_param_types", bi_fn_param_types);
    (void)ct_register_intrinsic("std/meta", "fn_return_type", bi_fn_return_type);
}
