#include "lower/emit.h"
#include "lower/enum_c.h"

#include <inttypes.h>
#include <limits.h>
#include <string.h>

#include "lower/view.h"
#include "sema/hir.h"
#include "sema/typer.h"       /* TyHost: field, variant and pragma metadata */
#include "syntax/ast.h"       /* UN_NEG for a signed literal */

/* aggregate definitions and the aggregate expression forms. Everything
   here reads typed HIR through lv_*; type spelling is ctype.h's job. */

static const TyHost *host_of(const EmitCx *cx) {
    return cx && cx->tctx ? tyctx_host(cx->tctx) : NULL;
}

static const char *sym_of(const EmitCx *cx, Sym s) {
    if (!cx || !cx->tctx || s == 0)
        return "";
    return tyctx_sym_str(cx->tctx, s);
}

/* ---- aggregate item collection ---- */

typedef struct Agg {
    const Type *ty;
    const HirDef *def;
} Agg;

typedef struct Aggs {
    Agg *v;
    uint32_t n;
} Aggs;

static bool is_agg_item(DefKind k) {
    return k == DK_STRUCT || k == DK_UNION || k == DK_ENUM;
}

static Aggs collect_aggs(EmitCx *cx, const HirUnit *u) {
    const HirDef *const *items;
    uint32_t n, i;
    Aggs a;

    a.v = NULL;
    a.n = 0;
    items = lv_unit_items(u, &n);
    if (items == NULL || n == 0)
        return a;
    a.v = arena_alloc(cx->arena, (size_t)n * sizeof *a.v);
    for (i = 0; i < n; i++) {
        const Type *t;

        if (!is_agg_item(lv_def_kind(items[i])))
            continue;
        if (lv_def_flags(items[i]) & DF_CINCLUDE)
            continue;                   /* the header declares its aggregates */
        t = lv_def_type(items[i]);
        if (lv_ty_kind(t) != TY_ADT || lv_ty_adt_decl(t) == NULL)
            continue;
        a.v[a.n].ty = t;
        a.v[a.n].def = items[i];
        a.n++;
    }
    return a;
}

/* A dependency edge is a by-value embedded aggregate: arrays and tuples are
   transparent, a pointer/borrow/owner/slice/fn boundary stops the walk. An
   aggregate's own fields are not followed - they become that aggregate's own
   edges when it is visited. */
static void dep_walk(EmitCx *cx, const Type *t, void (*visit)(const Type *, void *),
                     void *ud, unsigned depth) {
    uint32_t i;

    if (t == NULL || depth > 64)
        return;
    switch (lv_ty_kind(t)) {
    case TY_ADT:
        visit(t, ud);
        return;
    case TY_ARRAY:
        dep_walk(cx, lv_ty_elem(t), visit, ud, depth + 1);
        return;
    case TY_TUPLE:
        for (i = 0; i < lv_ty_tuple_n(t); i++)
            dep_walk(cx, lv_ty_tuple_at(t, i), visit, ud, depth + 1);
        return;
    default:
        return;               /* ptr/ref/own/gc/slice/str/fn/prims: no by-value edge */
    }
}

static void add_dep(const Type *t, void *ud) {
    Aggs *deps = ud;
    uint32_t i;

    for (i = 0; i < deps->n; i++)
        if (lv_ty_adt_decl(deps->v[i].ty) == lv_ty_adt_decl(t))
            return;
    deps->v[deps->n].ty = t;
    deps->v[deps->n].def = NULL;
    deps->n++;
}

static void dep_count(const Type *t, void *ud) {
    (void)t;
    (*(uint32_t *)ud)++;
}

/* Walk the by-value field types of one definition, handing each embedded
   aggregate to `visit`. */
static void aggs_walk(EmitCx *cx, const Agg *a, const TyHost *h, uint32_t flags,
                      void (*visit)(const Type *, void *), void *ud) {
    uint32_t i, j;

    if (flags & (ADF_STRUCT | ADF_UNION)) {
        uint32_t n = h->nfields ? h->nfields(h->self, a->ty) : 0;

        for (i = 0; i < n; i++)
            dep_walk(cx, h->field(h->self, a->ty, i), visit, ud, 0);
    } else if (flags & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, a->ty->decl) : 0;

        for (i = 0; i < nv; i++) {
            uint32_t nf = h->variant_nfields ? h->variant_nfields(h->self, a->ty, i) : 0;

            for (j = 0; j < nf; j++)
                dep_walk(cx, h->variant_field(h->self, a->ty, i, j), visit, ud, 0);
        }
    }
}

/* The by-value aggregates embedded in one definition (fields of a struct or
   union, payloads of an enum variant). A field may name an imported or
   prelude ADT, which is not one of this unit's aggregates, so the unit's
   aggregate count is not a bound on the dependencies: count the visits first
   and size the vector for them (LE-C5). `add_dep` deduplicates, so the visit
   count can only be larger than the number of entries stored. */
static Aggs aggs_of(EmitCx *cx, const Agg *a) {
    const TyHost *h = host_of(cx);
    Aggs deps;
    uint32_t flags, visits = 0;

    deps.v = NULL;
    deps.n = 0;
    if (h == NULL)
        return deps;
    flags = h->flags ? h->flags(h->self, a->ty->decl, NULL) : 0;
    aggs_walk(cx, a, h, flags, dep_count, &visits);
    deps.v = arena_alloc(cx->arena,
                         (size_t)(visits ? visits : 1) * sizeof *deps.v);
    aggs_walk(cx, a, h, flags, add_dep, &deps);
    return deps;
}

static int find_agg(const Aggs *aggs, const Type *t) {
    uint32_t i;

    for (i = 0; i < aggs->n; i++)
        if (lv_ty_adt_decl(aggs->v[i].ty) == lv_ty_adt_decl(t))
            return (int)i;
    return -1;
}

enum { AG_NEW, AG_ACTIVE, AG_DONE };

typedef struct Topo {
    EmitCx *cx;
    const Aggs *aggs;
    uint8_t *state;
    uint32_t *order;
    uint32_t norder;
    bool cycle;
} Topo;

static void topo_visit(Topo *tp, uint32_t idx) {
    Aggs deps;
    uint32_t i;

    if (tp->cycle || tp->state[idx] == AG_DONE)
        return;
    if (tp->state[idx] == AG_ACTIVE) {
        tp->cycle = true;
        return;
    }
    tp->state[idx] = AG_ACTIVE;
    deps = aggs_of(tp->cx, &tp->aggs->v[idx]);
    for (i = 0; i < deps.n; i++) {
        int j = find_agg(tp->aggs, deps.v[i].ty);

        if (j >= 0 && (uint32_t)j != idx)
            topo_visit(tp, (uint32_t)j);
    }
    tp->state[idx] = AG_DONE;
    tp->order[tp->norder++] = idx;
}

/* ---- definition emission ---- */

static bool bare_enum(EmitCx *cx, const Type *t) {
    const TyHost *h = host_of(cx);
    uint32_t nv, v;

    if (h == NULL || h->nvariants == NULL || h->variant_nfields == NULL)
        return false;
    nv = h->nvariants(h->self, t->decl);
    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

static bool put_field_decl(EmitCx *cx, Sb *b, const Type *ft, const char *name) {
    const char *d;

    if (lv_ty_kind(ft) == TY_TUPLE) {
        const char *tn = ctype_tuple_typedef(cx->w, ft);

        if (tn == NULL)
            return false;
        sb_printf(b, "%s %s", tn, name);
        return true;
    }
    d = ctype_of_decl(cx->w, ft, name);
    if (d == NULL)
        return false;
    sb_puts(b, d);
    return true;
}

static void put_record_attr(EmitCx *cx, const Type *t, Sb *b) {
    const TyHost *h = host_of(cx);
    uint32_t p = (h && h->pragmas) ? h->pragmas(h->self, t->decl) : 0;
    bool packed = (p & LP_PACKED) != 0;
    bool aligned = (p & LP_ALIGN) != 0;

    if (!packed && !aligned)
        return;
    sb_puts(b, " __attribute__((");
    if (packed)
        sb_puts(b, "packed");
    if (packed && aligned)
        sb_puts(b, ", ");
    if (aligned)
        sb_printf(b, "aligned(%" PRIu64 ")", h->align ? h->align(h->self, t->decl) : 0);
    sb_puts(b, "))");
}

static bool emit_record_atomic(EmitCx *cx, const Type *t, const char *tag) {
    unsigned bits = 0;

    if (!cx || !cx->w || !ctype_atomic_bits(cx->w, t, &bits))
        return false;
    cw_include(cx->w, "craft_thread.h", false);
    cw_printf(cx->w, CW_TYPES, "struct %s {\n    sc_atomic%u_t val;\n};\n", tag, bits);
    return true;
}

static bool emit_record_is_jmpbuf(EmitCx *cx, const Type *t) {
    const TyHost *h = host_of(cx);
    Sym nm;
    const char *s;

    if (!h || !h->name || !t || t->kind != TY_ADT || !t->decl)
        return false;
    nm = h->name(h->self, t->decl);
    s = nm ? sym_of(cx, nm) : NULL;
    return s && strcmp(s, "JmpBuf") == 0;
}

static bool emit_record(EmitCx *cx, const Type *t, const char *tag, bool is_union) {
    const TyHost *h = host_of(cx);
    uint32_t n = (h && h->nfields) ? h->nfields(h->self, t) : 0;
    uint32_t i;
    Sb b;

    if (!is_union && emit_record_is_jmpbuf(cx, t)) {
        cw_include(cx->w, "setjmp.h", true);
        cw_printf(cx->w, CW_TYPES, "struct %s { jmp_buf b; };\n", tag);
        return true;
    }
    b = (Sb){ 0 };
    sb_printf(&b, "%s %s {\n", is_union ? "union" : "struct", tag);
    /* Q68 / §4.3a: C99 has no empty struct, so a struct with no fields lowers
       to a one-member uint8_t struct — one byte of padding, size and alignment
       1, which is what the layout model reports and what the emitted
       sc_layout_chk_N asserts. Emitting `struct tag { }` instead made the
       generated C fail its own assertion (gcc gives the empty struct size 0). */
    if (n == 0)
        sb_puts(&b, "    uint8_t _dummy;\n");
    for (i = 0; i < n; i++) {
        const Type *ft = h->field ? h->field(h->self, t, i) : NULL;
        const char *name = (h && h->field_name)
            ? sym_of(cx, h->field_name(h->self, t->decl, i)) : "";
        Sb one = { 0 };

        if (ft == NULL || name[0] == 0 || !put_field_decl(cx, &one, ft, name)) {
            sb_free(&one);
            sb_free(&b);
            return false;
        }
        sb_printf(&b, "    %s;\n", sb_str(&one));
        sb_free(&one);
    }
    sb_printf(&b, "}");
    put_record_attr(cx, t, &b);
    sb_printf(&b, ";\n");
    cw_printf(cx->w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static const char *tag_ctype(uint32_t nv) {
    if (nv <= 256)
        return "uint8_t";
    if (nv <= 65536)
        return "uint16_t";
    return "uint32_t";
}

static void put_enum_member(Sb *b, const char *tag, const char *variant) {
    sb_printf(b, "%s_%s", tag, variant);
}

/* The discriminant is a bit pattern of the enum's underlying type, or of
   C `int` when no `: T` is written. A signed type prints its signed value;
   without `: T` a pattern whose sign bit is set can only be a negative
   constant (`enum E { A = -1 }`), since a value above INT64_MAX is not
   representable in the C enum either way. */
/* Q200: a plain enum with `: T` is `typedef T' E;` with each
   variant a literal cast to T'. The optional anonymous `enum { E_A = v };`
   is a debugger convenience only: C99 6.7.2.2p2 restricts an enumerator to
   the range of `int`, so a discriminant outside that range is left to the
   literal path (generated code never names these constants). */
static bool emit_typedef_enum(EmitCx *cx, const Type *t, const char *tag,
                              const Type *under) {
    const TyHost *h = host_of(cx);
    uint32_t nv = h->nvariants(h->self, t->decl);
    const char *ut = ctype_of(cx->w, under);
    uint32_t v;
    Sb b, cs;
    bool any = false;

    if (ut == NULL)
        return false;
    cw_include(cx->w, "stdint.h", true);
    b = (Sb){ 0 };
    cs = (Sb){ 0 };
    sb_printf(&b, "typedef %s %s;\n", ut, tag);
    for (v = 0; v < nv; v++) {
        const char *vn = sym_of(cx, h->variant_name(h->self, t->decl, v));
        uint64_t disc;
        bool neg;
        uint64_t mag;

        if (!h->variant_disc || !h->variant_disc(h->self, t->decl, v, &disc))
            continue;
        neg = enum_disc_neg(under, disc);
        mag = enum_disc_mag(disc, neg);
        if (neg) {
            if (mag > (uint64_t)INT_MAX + 1)
                continue;
        } else if (mag > (uint64_t)INT_MAX) {
            continue;
        }
        sb_puts(&cs, "    ");
        put_enum_member(&cs, tag, vn);
        if (neg)
            sb_printf(&cs, " = -%llu", (unsigned long long)mag);
        else
            sb_printf(&cs, " = %llu", (unsigned long long)mag);
        sb_puts(&cs, v + 1 < nv ? ",\n" : "\n");
        any = true;
    }
    if (any) {
        sb_puts(&b, "enum {\n");
        sb_puts(&b, sb_str(&cs));
        sb_puts(&b, "};\n");
    }
    sb_free(&cs);
    cw_printf(cx->w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_bare_enum(EmitCx *cx, const Type *t, const char *tag) {
    const TyHost *h = host_of(cx);
    uint32_t nv = h->nvariants(h->self, t->decl);
    const Type *under = enum_underlying_ty(cx->tctx, h, t);
    bool sgn = under && under->kind == TY_PRIM &&
               prim_is_signed((PrimKind)under->prim);
    uint32_t v;
    Sb b;

    if (under != NULL)
        return emit_typedef_enum(cx, t, tag, under);
    b = (Sb){ 0 };
    sb_printf(&b, "typedef enum %s {\n", tag);
    for (v = 0; v < nv; v++) {
        const char *vn = sym_of(cx, h->variant_name(h->self, t->decl, v));
        uint64_t disc;

        sb_puts(&b, "    ");
        put_enum_member(&b, tag, vn);
        /* the C member must carry the declared discriminant. The
           typed HIR has every variant's value (an implicit one is previous
           + 1), so writing it explicitly makes the C name's value the
           language value even when the source wrote `= e`, instead of
           relying on C's implicit 0,1,2 numbering. */
        if (h->variant_disc && h->variant_disc(h->self, t->decl, v, &disc)) {
            if (sgn || (under == NULL && (int64_t)disc < 0))
                sb_printf(&b, " = %" PRId64, (int64_t)disc);
            else
                sb_printf(&b, " = %" PRIu64, disc);
        }
        sb_puts(&b, v + 1 < nv ? ",\n" : "\n");
    }
    sb_printf(&b, "} %s;\n", tag);
    cw_printf(cx->w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_payload_enum(EmitCx *cx, const Type *t, const char *tag) {
    const TyHost *h = host_of(cx);
    uint32_t nv = h->nvariants(h->self, t->decl);
    uint32_t v;
    Sb b;
    bool any = false;

    const Type *under = enum_underlying_ty(cx->tctx, h, t);
    const char *tagty = under ? ctype_of(cx->w, under) : tag_ctype(nv);

    if (tagty == NULL)
        return false;
    cw_include(cx->w, "stdint.h", true);
    b = (Sb){ 0 };
    sb_printf(&b, "struct %s {\n    %s tag;\n    union {\n",
              tag, tagty);
    for (v = 0; v < nv; v++) {
        uint32_t nf = h->variant_nfields(h->self, t, v);
        const char *vn = sym_of(cx, h->variant_name(h->self, t->decl, v));
        const Type *pt;
        Sb one = { 0 };

        if (nf == 0)
            continue;
        if (nf == 1) {
            pt = h->variant_field(h->self, t, v, 0);
        } else {
            const Type **kids = arena_alloc(cx->arena, (size_t)nf * sizeof *kids);
            uint32_t k;

            for (k = 0; k < nf; k++)
                kids[k] = h->variant_field(h->self, t, v, k);
            pt = ty_tuple(cx->tctx, kids, nf);
        }
        if (pt == NULL || !put_field_decl(cx, &one, pt, vn)) {
            sb_free(&one);
            sb_free(&b);
            return false;
        }
        sb_printf(&b, "        %s;\n", sb_str(&one));
        sb_free(&one);
        any = true;
    }
    if (!any) {
        sb_free(&b);
        return emit_bare_enum(cx, t, tag);
    }
    sb_puts(&b, "    } payload;\n");
    sb_puts(&b, "}");
    put_record_attr(cx, t, &b);
    sb_printf(&b, ";\n");
    cw_printf(cx->w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_one_def(EmitCx *cx, const Type *t) {
    const TyHost *h = host_of(cx);
    const char *tag = ctype_adt_tag(cx->w, t);
    uint32_t flags;

    if (h == NULL || tag == NULL)
        return false;
    flags = h->flags ? h->flags(h->self, t->decl, NULL) : 0;
    if (flags & ADF_STRUCT) {
        if (emit_record_atomic(cx, t, tag))
            return true;
        return emit_record(cx, t, tag, false);
    }
    if (flags & ADF_UNION)
        return emit_record(cx, t, tag, true);
    if (flags & ADF_ENUM)
        return bare_enum(cx, t) ? emit_bare_enum(cx, t, tag)
                                : emit_payload_enum(cx, t, tag);
    return true;              /* opaque foreign: the header declares it */
}

/* Q200: a generic aggregate at an instantiation (`Option(E)`) is a
   distinct C type per type-argument list (ctype.c appends the arguments to
   the tag). Its definition is emitted on first use: ctype.c calls this from
   adt_name, so a type that appears only inside a function body or an
   expression still gets its typedef in CW_TYPES. cw_once makes the call
   idempotent and also breaks the recursion when a field names the same
   instantiation through a pointer (a forward typedef is written first). The
   host substitutes the arguments for every field, payload and discriminant
   query, so the emitted body is the monomorphised one. */
void emit_adt_instance(Cw *w, const Type *t, const char *tag) {
    EmitCx cx;
    const TyHost *h;
    uint32_t flags;
    Sb key;

    if (!w || !t || !tag || t->kind != TY_ADT)
        return;
    if (t->n == 0 || t->nct != 0)
        return;
    key = (Sb){ 0 };
    sb_printf(&key, "adtinst:%s", tag);
    if (!cw_once_shared(w, sb_str(&key))) {
        sb_free(&key);
        return;
    }
    sb_free(&key);
    memset(&cx, 0, sizeof cx);
    cx.w = w;
    cx.tctx = cw_tyctx(w);
    cx.arena = cw_arena(w);
    cx.model = cw_model(w);
    h = cx.tctx ? tyctx_host(cx.tctx) : NULL;
    if (!h)
        return;
    flags = h->flags ? h->flags(h->self, t->decl, NULL) : 0;
    if ((flags & (ADF_STRUCT | ADF_UNION)) ||
        ((flags & ADF_ENUM) && !bare_enum(&cx, t)))
        cw_printf(w, CW_TYPES_FWD, "typedef %s %s %s;\n",
                  (flags & ADF_UNION) ? "union" : "struct", tag, tag);
    if (!emit_one_def(&cx, t)) {
        cw_printf(w, CW_TYPES,
                  "/* E600-slice: cannot lower the instantiation %s */\n", tag);
        return;
    }
    ctype_layout_checks(w, t, tag);
}

/* A non-generic aggregate declared in a compiler-provided unit (the prelude's
   `Cancelled`, `Option`, `Result`, `Held`,...) has no translation unit of
   its own, so its C definition was never emitted anywhere: a build that named
   `Cancelled` in a signature used `sc_T9Cancelled` without declaring it. Emit such a definition on first use in the writer, like a
   generic instantiation; a toolchain std unit with runtime definitions owns
   its types and is skipped here. */
void emit_prelude_adt(Cw *w, const Type *t, const char *tag) {
    EmitCx cx;
    const HirDef *d;
    const HirUnit *u;
    const TyHost *h;
    uint32_t flags;
    Sb key;

    if (!w || !t || !tag || t->kind != TY_ADT || t->n != 0 || t->nct != 0)
        return;
    if (!cw_hir_units(w))
        return;
    d = lv_ty_adt_decl(t);
    u = lv_def_unit(d);
    /* A stub read from an interface has its own stub unit; the module's
       source unit is the authority for whether it is compiler-provided and
       whether it emits its own types. */
    if (u && u->mod && u->mod->unit)
        u = u->mod->unit;
    if (!u || !u->provided || lv_unit_has_runtime_defs(u))
        return;
    key = (Sb){ 0 };
    sb_printf(&key, "preludeadt:%s", tag);
    if (!cw_once_shared(w, sb_str(&key))) {
        sb_free(&key);
        return;
    }
    sb_free(&key);
    memset(&cx, 0, sizeof cx);
    cx.w = w;
    cx.tctx = cw_tyctx(w);
    cx.arena = cw_arena(w);
    cx.model = cw_model(w);
    h = cx.tctx ? tyctx_host(cx.tctx) : NULL;
    flags = (h && h->flags) ? h->flags(h->self, t->decl, NULL) : 0;
    if ((flags & (ADF_STRUCT | ADF_UNION)) ||
        ((flags & ADF_ENUM) && !bare_enum(&cx, t)))
        cw_printf(w, CW_TYPES_FWD, "typedef %s %s %s;\n",
                  (flags & ADF_UNION) ? "union" : "struct", tag, tag);
    if (!emit_one_def(&cx, t)) {
        cw_printf(w, CW_TYPES,
                  "/* E600-slice: cannot lower prelude type %s */\n", tag);
        return;
    }
    ctype_layout_checks(w, t, tag);
}

bool emit_type_defs(EmitCx *cx, const HirUnit *u) {
    Aggs aggs;
    Topo tp;
    uint32_t i;

    if (cx == NULL || cx->w == NULL || u == NULL)
        return false;
    aggs = collect_aggs(cx, u);
    if (aggs.n == 0)
        return true;

    tp.cx = cx;
    tp.aggs = &aggs;
    tp.state = arena_alloc(cx->arena, (size_t)aggs.n);
    memset(tp.state, AG_NEW, aggs.n);
    tp.order = arena_alloc(cx->arena, (size_t)aggs.n * sizeof *tp.order);
    tp.norder = 0;
    tp.cycle = false;

    /* Forward-declare every struct/union tag so a pointer field never needs
       the definition to precede it. A bare enum cannot be forward-declared in
       portable C, so it relies on the by-value order instead. */
    for (i = 0; i < aggs.n; i++) {
        const TyHost *h = host_of(cx);
        const char *tag = ctype_adt_tag(cx->w, aggs.v[i].ty);
        uint32_t flags = (h && h->flags) ? h->flags(h->self, aggs.v[i].ty->decl, NULL) : 0;

        if (tag == NULL)
            return false;
        if ((flags & ADF_ENUM) && bare_enum(cx, aggs.v[i].ty))
            continue;
        cw_printf(cx->w, CW_TYPES_FWD,
                  "typedef %s %s %s;\n",
                  (flags & ADF_UNION) ? "union" : "struct", tag, tag);
    }

    for (i = 0; i < aggs.n; i++)
        topo_visit(&tp, i);
    if (tp.cycle) {
        cw_printf(cx->w, CW_TYPES,
                  "/* E600-slice: recursive aggregate definition is not representable in C */\n");
        return false;
    }
    for (i = 0; i < tp.norder; i++) {
        const Agg *a = &aggs.v[tp.order[i]];
        const char *tag;

        if (!emit_one_def(cx, a->ty))
            return false;
        tag = ctype_adt_tag(cx->w, a->ty);
        if (tag != NULL)
            ctype_layout_checks(cx->w, a->ty, tag);
    }
    return true;
}
