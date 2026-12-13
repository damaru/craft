#include "lower/emit.h"

#include <inttypes.h>
#include <string.h>

#include "lower/view.h"
#include "sema/typer.h"       /* TyHost: field, variant and pragma metadata */
#include "syntax/ast.h"       /* UN_NEG for a signed literal */

/* n11: aggregate definitions and the aggregate expression forms.  Everything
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
   transparent, a pointer/borrow/owner/slice/fn boundary stops the walk.  An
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
   union, payloads of an enum variant).  A field may name an imported or
   prelude ADT, which is not one of this unit's aggregates, so the unit's
   aggregate count is not a bound on the dependencies: count the visits first
   and size the vector for them (LE-C5).  `add_dep` deduplicates, so the visit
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

static bool emit_record(EmitCx *cx, const Type *t, const char *tag, bool is_union) {
    const TyHost *h = host_of(cx);
    uint32_t n = (h && h->nfields) ? h->nfields(h->self, t) : 0;
    uint32_t i;
    Sb b;

    b = (Sb){ 0 };
    sb_printf(&b, "typedef %s %s {\n", is_union ? "union" : "struct", tag);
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
    sb_printf(&b, " %s;\n", tag);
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

static bool emit_bare_enum(EmitCx *cx, const Type *t, const char *tag) {
    const TyHost *h = host_of(cx);
    uint32_t nv = h->nvariants(h->self, t->decl);
    uint32_t v;
    Sb b;

    b = (Sb){ 0 };
    sb_printf(&b, "typedef enum %s {\n", tag);
    for (v = 0; v < nv; v++) {
        const char *vn = sym_of(cx, h->variant_name(h->self, t->decl, v));

        sb_puts(&b, "    ");
        put_enum_member(&b, tag, vn);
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

    cw_include(cx->w, "stdint.h", true);
    b = (Sb){ 0 };
    sb_printf(&b, "typedef struct %s {\n    %s tag;\n    union {\n",
              tag, tag_ctype(nv));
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
    sb_printf(&b, " %s;\n", tag);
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
    if (flags & ADF_STRUCT)
        return emit_record(cx, t, tag, false);
    if (flags & ADF_UNION)
        return emit_record(cx, t, tag, true);
    if (flags & ADF_ENUM)
        return bare_enum(cx, t) ? emit_bare_enum(cx, t, tag)
                                : emit_payload_enum(cx, t, tag);
    return true;              /* opaque foreign: the header declares it */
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
       the definition to precede it.  A bare enum cannot be forward-declared in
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

/* ---- aggregate expressions ---- */

static bool pointerish(const Type *t) {
    switch (lv_ty_kind(t)) {
    case TY_PTR: case TY_REF: case TY_MUT: case TY_OWN: case TY_GC:
        return true;
    default:
        return false;
    }
}

static void put_c_string(Sb *b, const uint8_t *p, size_t n) {
    size_t i;

    sb_putc(b, '"');
    for (i = 0; i < n; i++) {
        unsigned char c = p[i];

        if (c == '\\' || c == '"') {
            sb_putc(b, '\\');
            sb_putc(b, (char)c);
        } else if (c == '\n') {
            sb_puts(b, "\\n");
        } else if (c == '\t') {
            sb_puts(b, "\\t");
        } else {
            sb_putc(b, (char)c);
        }
    }
    sb_putc(b, '"');
}

static bool put_expr(EmitCx *cx, Sb *b, const HirExpr *e);

static bool put_struct_lit(EmitCx *cx, Sb *b, const HirExpr *e) {
    const Type *t = lv_expr_type(e);
    const TyHost *h = host_of(cx);
    const char *tag = ctype_adt_tag(cx->w, t);
    const HirExpr *const *vals;
    const Sym *fnames;
    uint32_t n = 0, nf = 0, i;

    if (tag == NULL || h == NULL)
        return false;
    vals = lv_expr_list(e, &n);
    fnames = lv_expr_fnames(e, &nf);
    sb_printf(b, "(%s){", tag);
    for (i = 0; i < n; i++) {
        const char *name;

        if (fnames && i < nf) {
            name = sym_of(cx, fnames[i]);
        } else {
            name = (h->field_name) ? sym_of(cx, h->field_name(h->self, t->decl, i)) : "";
        }
        if (name[0] == 0)
            return false;
        sb_printf(b, "%s .%s = ", i == 0 ? "" : ",", name);
        if (!put_expr(cx, b, vals[i]))
            return false;
    }
    sb_puts(b, " }");
    return true;
}

static bool put_member(EmitCx *cx, Sb *b, const HirExpr *e) {
    const char *name = sym_of(cx, lv_expr_name(e));

    if (name[0] == 0)
        return false;
    sb_putc(b, '(');
    if (!put_expr(cx, b, lv_expr_a(e)))
        return false;
    sb_printf(b, ")%s%s", pointerish(lv_expr_type(lv_expr_a(e))) ? "->" : ".", name);
    return true;
}

static bool put_tuple_field(EmitCx *cx, Sb *b, const HirExpr *e) {
    sb_putc(b, '(');
    if (!put_expr(cx, b, lv_expr_a(e)))
        return false;
    sb_printf(b, ").f%u", lv_expr_op(e));
    return true;
}

static bool find_variant(EmitCx *cx, const Type *et, Sym name, uint32_t *out) {
    const TyHost *h = host_of(cx);
    const char *want = sym_of(cx, name);
    uint32_t nv, v;

    if (h == NULL || h->nvariants == NULL || h->variant_name == NULL)
        return false;
    nv = h->nvariants(h->self, et->decl);
    for (v = 0; v < nv; v++) {
        const char *vn = sym_of(cx, h->variant_name(h->self, et->decl, v));

        if (want[0] != 0 && strcmp(vn, want) == 0) {
            *out = v;
            return true;
        }
    }
    return false;
}

static bool put_variant(EmitCx *cx, Sb *b, const HirExpr *e) {
    const Type *et = lv_expr_type(e);
    const TyHost *h = host_of(cx);
    const char *tag = ctype_adt_tag(cx->w, et);
    const char *vn;
    const HirExpr *const *args;
    uint32_t idx = 0, nv, nf, na = 0, i;

    if (tag == NULL || h == NULL || !find_variant(cx, et, lv_expr_name(e), &idx))
        return false;
    vn = sym_of(cx, lv_expr_name(e));
    nv = h->nvariants(h->self, et->decl);
    if (bare_enum(cx, et)) {
        sb_printf(b, "((%s)", tag);
        put_enum_member(b, tag, vn);
        sb_puts(b, ")");
        return true;
    }
    nf = h->variant_nfields ? h->variant_nfields(h->self, et, idx) : 0;
    args = lv_expr_list(e, &na);
    sb_printf(b, "((%s){ .tag = (%s)", tag, tag_ctype(nv));
    put_enum_member(b, tag, vn);
    if (nf > 0) {
        sb_printf(b, ", .payload = { .%s = ", vn);
        if (nf == 1) {
            if (!put_expr(cx, b, na > 0 ? args[0] : NULL))
                return false;
        } else {
            sb_puts(b, "{");
            for (i = 0; i < nf; i++) {
                sb_printf(b, "%s .f%u = ", i == 0 ? "" : ",", i);
                if (!put_expr(cx, b, i < na ? args[i] : NULL))
                    return false;
            }
            sb_puts(b, " }");
        }
        sb_puts(b, " }");
    }
    sb_puts(b, " })");
    return true;
}

static bool put_expr(EmitCx *cx, Sb *b, const HirExpr *e) {
    uint32_t k;

    if (e == NULL)
        return false;
    k = lv_expr_kind(e);
    switch (k) {
    case HX_INT:
        sb_printf(b, "%" PRIu64, lv_expr_u64(e));
        return true;
    case HX_FLOAT: {
        const char *s = lv_expr_float(e);

        if (s == NULL)
            return false;
        sb_puts(b, s);
        return true;
    }
    case HX_STR: {
        size_t n = 0;
        const uint8_t *p = lv_expr_str(e, &n);

        if (p == NULL)
            return false;
        put_c_string(b, p, n);
        return true;
    }
    case HX_QUAL:
        /* `o.field` overlaps with a qualified path: the HIR keeps the base in
           .a when the qualifier is a value, and leaves it null for a module or
           an enum variant path. */
        if (lv_expr_a(e) != NULL && lv_expr_name(e) != 0)
            return put_member(cx, b, e);
        /* fall through */
    case HX_LOCAL: case HX_DEF: {
        const char *name = lv_def_text(cx->tctx, lv_expr_def(e));

        if (name == NULL || name[0] == 0)
            return false;
        sb_puts(b, name);
        return true;
    }
    case HX_MEMBER:
        return put_member(cx, b, e);
    case HX_STRUCTLIT:
        return put_struct_lit(cx, b, e);
    case HX_UNARY:
        if (lv_expr_op(e) == UN_NEG) {
            sb_putc(b, '(');
            sb_putc(b, '-');
            if (!put_expr(cx, b, lv_expr_a(e)))
                return false;
            sb_putc(b, ')');
            return true;
        }
        return false;
    default:
        if (k == HK_FIELD_TUPLE)
            return put_tuple_field(cx, b, e);
        if (k == HK_VARIANT)
            return put_variant(cx, b, e);
        return false;
    }
}

bool emit_struct_lit(EmitCx *cx, const HirExpr *e) {
    if (cx == NULL || cx->out == NULL)
        return false;
    return put_expr(cx, cx->out, e);
}
