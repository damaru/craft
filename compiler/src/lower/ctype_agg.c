#include "lower/ctype.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "base/strbuf.h"
#include "lower/ctype_int.h"
#include "lower/names.h"
#include "sema/enum_under.h"
#include "sema/hir.h"
#include "sema/typer.h"

/* lower aggregate and helper type definitions (D5, Q68, Q200, Q205). */

static TyCtx *tc_of(Cw *w) { return w ? cw_tyctx(w) : NULL; }
static const TyHost *host_of(Cw *w) {
    TyCtx *tc = tc_of(w);

    return tc ? tyctx_host(tc) : NULL;
}
static const char *sym_of(Cw *w, Sym s) {
    TyCtx *tc = tc_of(w);

    if (!s)
        return "";
    if (tc) {
        const char *p = tyctx_sym_str(tc, s);

        return p ? p : "";
    }
    {
        const char *p = intern_str_any(s);

        return p ? p : "";
    }
}
static const char *esc_field(Cw *w, const char *id) {
    return cname_escape(cw_arena(w), id && id[0] ? id : "_", NULL);
}
static bool is_cinc_type(const Type *t) {
    const HirDef *d = t ? (const HirDef *)(const void *)t->decl : NULL;

    return d && (d->flags & DF_CINCLUDE) != 0;
}

static bool is_void_ty(const Type *t) {
    const Type *p = t ? ty_prune(t) : NULL;

    return p && p->kind == TY_PRIM && p->prim == P_VOID;
}
static bool is_held_ty(Cw *w, const Type *t) {
    const TyHost *h = host_of(w);
    const Type *p = t ? ty_prune(t) : NULL;

    if (!h || !h->flags || !p || p->kind != TY_ADT || !p->decl)
        return false;
    return (h->flags(h->self, p->decl, NULL) & ADF_HELD) != 0;
}
static bool field_is_ghost(const Type *t, uint32_t i) {
    const HirDef *ad;

    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    ad = (const HirDef *)t->decl;
    return (ad->kind == DK_STRUCT || ad->kind == DK_UNION) &&
           i < ad->as.agg.fields.n &&
           (ad->as.agg.fields.v[i]->flags & DF_GHOST) != 0;
}
static bool omit_field(Cw *w, const Type *t) {
    return t == NULL || is_void_ty(t) || is_held_ty(w, t);
}
static uint32_t adt_flags(Cw *w, const Type *t) {
    const TyHost *h = host_of(w);

    return (h && h->flags && t && t->decl) ? h->flags(h->self, t->decl, NULL) : 0;
}

/* ---- Q200 enum underlying type ---- */
static const Type *written_underlying(Cw *w, const Type *t) {
    const TyHost *h = host_of(w);
    const Type *u;

    if (!h || !h->enum_underlying || !t || !t->decl)
        return NULL;
    u = h->enum_underlying(h->self, t->decl);
    u = u ? ty_prune(u) : NULL;
    return (u && u->kind == TY_PRIM && u->prim != P_VOID) ? u : NULL;
}

static const char *by_count_tag(uint32_t nv) {
    if (nv <= 256)
        return "uint8_t";
    if (nv <= 65536)
        return "uint16_t";
    return "uint32_t";
}

static bool enum_disc_of(Cw *w, const Type *t, uint32_t v, uint64_t *out) {
    const TyHost *h = host_of(w);

    if (!out)
        return false;
    *out = v;
    if (h && h->variant_disc && h->variant_disc(h->self, t->decl, v, out))
        return true;
    return false;
}

/* ---- layout model fallback and recursive filtered layout ---- */

static const LayoutModel *model_of(Cw *w) {
    static LayoutModel host;
    static bool ready;

    if (w && cw_model(w) != NULL)
        return cw_model(w);
    if (!ready) {
        TargetCfg t;

        tcfg_host(&t);
        layout_model_from(&t, &host);
        ready = true;
    }
    return &host;
}

static bool prim_sz(const LayoutModel *m, PrimKind p, SzAl *out) {
    LayoutPrim lp;

    switch (p) {
    case P_I8: lp = LP_I8; break;
    case P_I16: lp = LP_I16; break;
    case P_I32: lp = LP_I32; break;
    case P_I64: lp = LP_I64; break;
    case P_U8: lp = LP_I8; break;
    case P_U16: lp = LP_I16; break;
    case P_U32: lp = LP_I32; break;
    case P_U64: lp = LP_I64; break;
    case P_ISIZE: lp = LP_ISIZE; break;
    case P_USIZE: lp = LP_USIZE; break;
    case P_C_CHAR: lp = LP_C_CHAR; break;
    case P_C_SCHAR: lp = LP_C_CHAR; break;
    case P_C_UCHAR: lp = LP_C_CHAR; break;
    case P_C_SHORT: lp = LP_C_SHORT; break;
    case P_C_USHORT: lp = LP_C_SHORT; break;
    case P_C_INT: lp = LP_C_INT; break;
    case P_C_UINT: lp = LP_C_INT; break;
    case P_C_LONG: lp = LP_C_LONG; break;
    case P_C_ULONG: lp = LP_C_LONG; break;
    case P_C_LLONG: lp = LP_C_LLONG; break;
    case P_C_ULLONG: lp = LP_C_LLONG; break;
    case P_C_SSIZE: lp = LP_C_SSIZE; break;
    case P_F32: lp = LP_F32; break;
    case P_F64: lp = LP_F64; break;
    case P_BOOL: lp = LP_BOOL; break;
    case P_CHAR: lp = LP_CHAR; break;
    default: return false;
    }
    *out = m->p[lp];
    return out->size != 0 && out->align != 0;
}

static bool cty_layout(Cw *w, const Type *t, Layout *out, int depth);

static bool cty_layout_struct(Cw *w, const Type *t, bool is_union, Layout *out, int depth) {
    const TyHost *h = host_of(w);
    const LayoutModel *m = model_of(w);
    TyCtx *tc = tc_of(w);
    const LayoutTypeOps *ops = tc ? tc_layout_ops(tc) : NULL;
    LayoutAttr at = { false, 0 };
    SzAl *it = NULL;
    uint32_t n, i, kept = 0;
    uint32_t prag = (ops && ops->pragmas) ? ops->pragmas(ops->cx, t) : 0;

    if (!h || !h->nfields || !h->field)
        return false;
    n = h->nfields(h->self, t);
    if (n)
        it = arena_alloc(cw_arena(w), (size_t)n * sizeof *it);
    for (i = 0; i < n; i++) {
        const Type *ft = h->field(h->self, t, i);
        Layout fl;

        if (field_is_ghost(t, i) || omit_field(w, ft))
            continue;
        if (!cty_layout(w, ft, &fl, depth + 1))
            return false;
        it[kept].size = (uint32_t)fl.size;
        it[kept].align = (uint32_t)fl.align;
        kept++;
    }
    at.packed = (prag & LP_PACKED) != 0;
    if (prag & LP_ALIGN) {
        uint64_t req = (ops && ops->align_req) ? ops->align_req(ops->cx, t) : 0;

        if (req > UINT32_MAX)
            return false;
        at.align = (uint32_t)req;
    }
    if (is_union)
        return layout_union(m, it, kept, out);
    return layout_struct(m, it, kept, at, cw_arena(w), out);
}

static bool cty_layout(Cw *w, const Type *t, Layout *out, int depth) {
    const LayoutModel *m = model_of(w);
    const TyHost *h = host_of(w);
    const Type *p = t ? ty_prune(t) : NULL;
    SzAl s;

    if (!p || !out || depth > 128)
        return false;
    switch (p->kind) {
    case TY_PRIM:
        if (p->prim == P_VOID) {
            out->size = 0;
            out->align = 1;
            return true;
        }
        if (!prim_sz(m, (PrimKind)p->prim, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        return true;
    case TY_STR:
    case TY_SLICE:
    case TY_SLICE_MUT: {
        SzAl pair[2];

        pair[0] = m->p[LP_PTR];
        pair[1] = m->p[LP_USIZE];
        return layout_struct(m, pair, 2, (LayoutAttr){ false, 0 }, cw_arena(w), out);
    }
    case TY_PTR:
    case TY_CONST:
        out->size = m->p[LP_PTR].size;
        out->align = m->p[LP_PTR].align;
        return out->size != 0 && out->align != 0;
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT: {
        const Type *e = p->elem ? ty_prune(p->elem) : NULL;

        if (e && e->kind == TY_FN) {
            size_t words = (p->kind == TY_OWN || p->kind == TY_GC) ? 3 : 2;
            SzAl items[3];

            items[0] = m->p[LP_PTR];
            items[1] = m->p[LP_PTR];
            items[2] = m->p[LP_PTR];
            return layout_struct(m, items, words, (LayoutAttr){ false, 0 }, cw_arena(w), out);
        }
        out->size = m->p[LP_PTR].size;
        out->align = m->p[LP_PTR].align;
        return out->size != 0 && out->align != 0;
    }
    case TY_FN:
        out->size = m->p[LP_FNPTR].size;
        out->align = m->p[LP_FNPTR].align;
        return out->size != 0 && out->align != 0;
    case TY_ARRAY: {
        Layout el;
        uint64_t n = (p->len && p->len->k == CONST_VAL) ? p->len->val : 0;
        SzAl es;

        if (!cty_layout(w, p->elem, &el, depth + 1))
            return false;
        es.size = (uint32_t)el.size;
        es.align = (uint32_t)el.align;
        if (!layout_array(&es, n, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        return true;
    }
    case TY_TUPLE: {
        SzAl *it = NULL;
        uint32_t i, kept = 0;

        if (p->n)
            it = arena_alloc(cw_arena(w), (size_t)p->n * sizeof *it);
        for (i = 0; i < p->n; i++) {
            Layout fl;

            if (omit_field(w, p->kids[i]))
                continue;
            if (!cty_layout(w, p->kids[i], &fl, depth + 1))
                return false;
            it[kept].size = (uint32_t)fl.size;
            it[kept].align = (uint32_t)fl.align;
            kept++;
        }
        return layout_struct(m, it, kept, (LayoutAttr){ false, 0 }, cw_arena(w), out);
    }
    case TY_ADT: {
        uint32_t f = adt_flags(w, p);
        unsigned abits = 0;

        if (ctype_atomic_bits(w, p, &abits)) {
            (void)abits;
            if (m->max_align == 0)
                return false;
            out->size = m->max_align;
            out->align = m->max_align;
            out->off = arena_alloc(cw_arena(w), sizeof *out->off);
            out->off[0] = 0;
            out->n = 1;
            return true;
        }
        if (f & ADF_HELD) {
            out->size = 1;
            out->align = 1;
            return true;
        }
        if (f & (ADF_STRUCT | ADF_UNION))
            return cty_layout_struct(w, p, (f & ADF_UNION) != 0, out, depth);
        if (f & ADF_ENUM) {
            const Type *u = written_underlying(w, p);
            uint32_t nv = (h && h->nvariants) ? h->nvariants(h->self, p->decl) : 0;
            Layout *pl = NULL;
            SzAl tag, *ptag = NULL;
            uint32_t v;

            if (u) {
                if (!cty_layout(w, u, out, depth + 1))
                    return false;
                if (nv && h && h->variant_nfields) {
                    bool any = false;
                    for (v = 0; v < nv; v++)
                        if (h->variant_nfields(h->self, p, v) != 0)
                            any = true;
                    if (!any)
                        return true;       /* plain enum: T */
                } else {
                    return true;
                }
            } else {
                bool any = false;

                if (nv && h && h->variant_nfields)
                    for (v = 0; v < nv; v++)
                        if (h->variant_nfields(h->self, p, v) != 0)
                            any = true;
                if (!any) {
                    /* Plain payloadless enum without `: T`: emitted as a C
                       `enum` (int width/align) unless its discriminants exceed
                       C `int`, in which case enum_under_prim_type gives the
                       fixed-width integer type. */
                    PrimKind up = enum_under_prim_type(h, p);

                    if (!prim_sz(m, up != P_VOID ? up : P_C_INT, &tag))
                        return false;
                    out->size = tag.size;
                    out->align = tag.align;
                    out->off = NULL;
                    out->n = 0;
                    return true;
                }
            }
            if (u) {
                Layout ul;

                if (!cty_layout(w, u, &ul, depth + 1))
                    return false;
                tag.size = (uint32_t)ul.size;
                tag.align = (uint32_t)ul.align;
                ptag = &tag;
            } else if (nv <= 256) {
                if (!prim_sz(m, P_U8, &tag))
                    return false;
                ptag = &tag;
            } else if (nv <= 65536) {
                if (!prim_sz(m, P_U16, &tag))
                    return false;
                ptag = &tag;
            } else {
                if (!prim_sz(m, P_U32, &tag))
                    return false;
                ptag = &tag;
            }
            pl = arena_alloc(cw_arena(w), (size_t)(nv ? nv : 1) * sizeof *pl);
            for (v = 0; v < nv; v++) {
                uint32_t nf = (h && h->variant_nfields) ? h->variant_nfields(h->self, p, v) : 0;
                uint32_t i, kept = 0;
                SzAl *it = nf ? arena_alloc(cw_arena(w), (size_t)nf * sizeof *it) : NULL;
                Layout fl;

                for (i = 0; i < nf; i++) {
                    const Type *ft = h->variant_field ? h->variant_field(h->self, p, v, i) : NULL;

                    if (omit_field(w, ft))
                        continue;
                    if (!cty_layout(w, ft, &fl, depth + 1))
                        return false;
                    it[kept].size = (uint32_t)fl.size;
                    it[kept].align = (uint32_t)fl.align;
                    kept++;
                }
                if (kept == 0) {
                    pl[v].size = 0;
                    pl[v].align = 1;
                    pl[v].off = NULL;
                    pl[v].n = 0;
                } else if (!layout_struct(m, it, kept, (LayoutAttr){ false, 0 }, cw_arena(w), &pl[v])) {
                    return false;
                }
            }
            return layout_enum(m, nv, ptag, pl, cw_arena(w), out);
        }
        return false;
    }
    case TY_VEC:
        return false;                  /*  owns vector layouts */
    default:
        return false;
    }
}

static bool is_jmpbuf_adt(Cw *w, const Type *t);

void cty_layout_checks(Cw *w, const Type *t, const char *cname_for_checks) {
    const Type *p = t ? ty_prune(t) : NULL;
    const TyHost *h = host_of(w);
    TyCtx *tc = tc_of(w);
    Layout l;
    const char *cn = cname_for_checks;
    char *expr, *what;
    size_t slen;
    uint32_t i, nv, v;

    if (!w || !p || !cn || !tc || !h)
        return;
    if (p->kind == TY_ADT && is_jmpbuf_adt(w, p))
        return;
    slen = strlen(cn) + 64;
    expr = arena_alloc(cw_arena(w), slen);
    what = arena_alloc(cw_arena(w), slen);
    if (p->kind == TY_ADT) {
        uint32_t f = adt_flags(w, p);

        if (f & ADF_OPAQUE)
            return;
        if (f & ADF_ENUM) {
            const Type *u = written_underlying(w, p);
            bool payload = false;

            nv = h->nvariants ? h->nvariants(h->self, p->decl) : 0;
            for (v = 0; v < nv; v++)
                if (h->variant_nfields && h->variant_nfields(h->self, p, v) != 0)
                    payload = true;
            if (!u && !payload)
                return;                 /* C enum width is implementation-defined */
        }
    }
    if (!cty_layout(w, p, &l, 0))
        return;
    cw_include(w, "stddef.h", true);
    cw_include(w, "craft_base.h", true);
    /* cwriter formats the check expressions itself; provide the sizeof text. */
    snprintf(expr, slen, "sizeof(%s)", cn);
    snprintf(what, slen, "%s size", cn);
    cw_layout_chk(w, LC_SIZE, expr, l.size, what);
    snprintf(expr, slen, "SC_ALIGNOF(%s)", cn);
    snprintf(what, slen, "%s align", cn);
    cw_layout_chk(w, LC_ALIGN, expr, l.align, what);

    if (p->kind == TY_TUPLE) {
        uint32_t kept = 0;

        for (i = 0; i < p->n; i++) {
            char field[16];

            if (omit_field(w, p->kids[i]))
                continue;
            snprintf(field, sizeof field, "f%u", i);
            snprintf(expr, slen, "offsetof(%s, %s)", cn, field);
            snprintf(what, slen, "%s.%s offset", cn, field);
            cw_layout_chk(w, LC_OFFSET, expr, l.off ? l.off[kept] : 0, what);
            kept++;
        }
    } else if (p->kind == TY_ADT && (adt_flags(w, p) & (ADF_STRUCT | ADF_UNION)) &&
               !(adt_flags(w, p) & ADF_HELD)) {
        uint32_t n = h->nfields ? h->nfields(h->self, p) : 0;
        uint32_t kept = 0;

        for (i = 0; i < n; i++) {
            const Type *ft = h->field ? h->field(h->self, p, i) : NULL;
            Sym s = h->field_name ? h->field_name(h->self, p->decl, i) : 0;
            const char *raw = sym_of(w, s);

            if (field_is_ghost(p, i) || omit_field(w, ft) || !raw[0])
                continue;
            {
                /* A cinclude'd C struct keeps its exact member names, even
                   when C reserves one (e.g. `rand`). */
                const char *fn = (adt_flags(w, p) & ADF_CINCLUDE)
                                     ? raw : esc_field(w, raw);

                snprintf(expr, slen, "offsetof(%s, %s)", cn, fn);
                snprintf(what, slen, "%s.%s offset", cn, fn);
                cw_layout_chk(w, LC_OFFSET, expr, l.off ? l.off[kept] : 0, what);
            }
            kept++;
        }
    }
}

/* ---- definition emission ---- */

void cty_agg_str(Cw *w) {
    if (!w)
        return;
    cw_include(w, "craft_str.h", false);
}

void cty_agg_forward(Cw *w, const Type *t, const char *tag) {
    const TyHost *h = host_of(w);
    uint32_t f, nv = 0, v;
    bool payload = false, want = false;
    const char *kw = "struct";
    char key[512];

    if (!w || !t || !tag || t->kind != TY_ADT)
        return;
    if (is_cinc_type(t))
        return;                         /* the cinclude'd header declares it */
    f = adt_flags(w, t);
    if (f & ADF_OPAQUE)
        return;
    if (f & ADF_UNION) {
        want = true;
        kw = "union";
    } else if (f & (ADF_STRUCT | ADF_HELD)) {
        want = true;
    } else if (f & ADF_ENUM) {
        nv = (h && h->nvariants) ? h->nvariants(h->self, t->decl) : 0;
        for (v = 0; v < nv; v++) {
            uint32_t nf = (h && h->variant_nfields) ? h->variant_nfields(h->self, t, v) : 0;
            uint32_t i;

            for (i = 0; i < nf; i++) {
                const Type *ft = h->variant_field ? h->variant_field(h->self, t, v, i) : NULL;

                if (!omit_field(w, ft))
                    payload = true;
            }
        }
        want = payload;
    }
    if (!want)
        return;
    snprintf(key, sizeof key, "cty:fwd:%s", tag);
    if (cw_once_shared(w, key))
        cw_printf(w, CW_TYPES_FWD, "typedef %s %s %s;\n", kw, tag, tag);
}

static void put_record_attr(Cw *w, const Type *t, char *buf, size_t cap) {
    TyCtx *tc = tc_of(w);
    const LayoutTypeOps *ops = tc ? tc_layout_ops(tc) : NULL;
    uint32_t p = (ops && ops->pragmas) ? ops->pragmas(ops->cx, t) : 0;
    bool packed = (p & LP_PACKED) != 0;
    bool aligned = (p & LP_ALIGN) != 0;
    uint64_t al = (ops && ops->align_req) ? ops->align_req(ops->cx, t) : 0;

    buf[0] = 0;
    if (!packed && !aligned)
        return;
    if (packed && aligned)
        snprintf(buf, cap, " __attribute__((packed, aligned(%" PRIu64 ")))", al);
    else if (packed)
        snprintf(buf, cap, " __attribute__((packed))");
    else
        snprintf(buf, cap, " __attribute__((aligned(%" PRIu64 ")))", al);
}

static bool is_jmpbuf_adt(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    Sym nm;
    const char *s;

    if (!h || !h->name || !t || t->kind != TY_ADT || !t->decl)
        return false;
    nm = h->name(h->self, t->decl);
    s = nm ? tyctx_sym_str(tc, nm) : NULL;
    return s && strcmp(s, "JmpBuf") == 0;
}

static bool emit_jmpbuf(Cw *w, const char *tag) {
    cw_include(w, "setjmp.h", true);
    cw_printf(w, CW_TYPES, "struct %s { jmp_buf b; };\n", tag);
    return true;
}

static bool emit_atomic_struct(Cw *w, const Type *t, const char *tag) {
    unsigned bits = 0;

    if (!w || !t || !tag || !ctype_atomic_bits(w, t, &bits))
        return false;
    cw_include(w, "craft_thread.h", false);
    cw_printf(w, CW_TYPES, "struct %s {\n    sc_atomic%u_t val;\n};\n", tag, bits);
    return true;
}

static bool emit_struct(Cw *w, const Type *t, const char *tag, bool is_union) {
    const TyHost *h = host_of(w);
    uint32_t n = (h && h->nfields) ? h->nfields(h->self, t) : 0;
    uint32_t i, kept = 0;
    char attr[96];
    Sb b = { 0 };

    sb_printf(&b, "%s %s {\n", is_union ? "union" : "struct", tag);
    for (i = 0; i < n; i++) {
        const Type *ft = h->field ? h->field(h->self, t, i) : NULL;
        Sym s = h->field_name ? h->field_name(h->self, t->decl, i) : 0;
        const char *raw = sym_of(w, s);
        const char *fn, *decl;

        if (field_is_ghost(t, i) || omit_field(w, ft) || !raw[0])
            continue;
        fn = esc_field(w, raw);
        decl = cty_decl(w, ft, fn);
        if (!decl) {
            sb_free(&b);
            return false;
        }
        sb_printf(&b, "    %s;\n", decl);
        kept++;
    }
    if (kept == 0)
        sb_puts(&b, "    uint8_t _dummy;\n");
    put_record_attr(w, t, attr, sizeof attr);
    sb_printf(&b, "}%s;\n", attr);
    cw_printf(w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_tuple(Cw *w, const Type *t, const char *tag) {
    uint32_t i, kept = 0;
    Sb b = { 0 };

    sb_printf(&b, "typedef struct %s {\n", tag);
    for (i = 0; i < t->n; i++) {
        char fname[16];
        const char *decl;

        if (omit_field(w, t->kids[i]))
            continue;
        snprintf(fname, sizeof fname, "f%u", i);
        decl = cty_decl(w, t->kids[i], fname);
        if (!decl) {
            sb_free(&b);
            return false;
        }
        sb_printf(&b, "    %s;\n", decl);
        kept++;
    }
    if (kept == 0)
        sb_puts(&b, "    uint8_t _dummy;\n");
    sb_printf(&b, "} %s;\n", tag);
    cw_printf(w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_plain_under_enum(Cw *w, const Type *t, const char *tag) {
    const Type *u = written_underlying(w, t);
    const char *un;

    if (!u)
        return false;
    un = cty_name(w, u);
    if (!un)
        return false;
    cw_include(w, "stdint.h", true);
    cw_printf(w, CW_TYPES, "typedef %s %s;\n", un, tag);
    return true;
}

static bool emit_bare_enum(Cw *w, const Type *t, const char *tag) {
    const Type *u = written_underlying(w, t);
    const TyHost *h = host_of(w);
    uint32_t nv = (h && h->nvariants) ? h->nvariants(h->self, t->decl) : 0;
    uint32_t v;

    if (u)
        return emit_plain_under_enum(w, t, tag);
    cw_printf(w, CW_TYPES, "typedef enum %s {\n", tag);
    for (v = 0; v < nv; v++) {
        const char *vn = sym_of(w, h->variant_name ? h->variant_name(h->self, t->decl, v) : 0);
        uint64_t disc = v;
        bool neg;

        (void)enum_disc_of(w, t, v, &disc);
        neg = (int64_t)disc < 0;
        cw_printf(w, CW_TYPES, "    %s_%s = %s%" PRIu64 "%s%s\n",
                  tag, esc_field(w, vn), neg ? "-" : "",
                  neg ? (uint64_t)0 - disc : disc,
                  v + 1 < nv ? "," : "", "");
    }
    cw_printf(w, CW_TYPES, "} %s;\n", tag);
    return true;
}

static bool emit_payload_enum(Cw *w, const Type *t, const char *tag) {
    const Type *u = written_underlying(w, t);
    const TyHost *h = host_of(w);
    uint32_t nv = (h && h->nvariants) ? h->nvariants(h->self, t->decl) : 0;
    uint32_t v, members = 0;
    const char *tagty;
    char attr[96];
    Sb b = { 0 };

    if (u) {
        tagty = cty_name(w, u);
    } else {
        PrimKind up = enum_under_prim_type(h, t);

        tagty = up != P_VOID ? cty_name(w, ty_prim(tc_of(w), up)) : by_count_tag(nv);
    }
    if (!tagty)
        return false;
    cw_include(w, "stdint.h", true);
    sb_printf(&b, "struct %s {\n    %s tag;\n    union {\n", tag, tagty);
    for (v = 0; v < nv; v++) {
        uint32_t nf = h->variant_nfields ? h->variant_nfields(h->self, t, v) : 0;
        uint32_t i, kept = 0;
        const char *vn = sym_of(w, h->variant_name ? h->variant_name(h->self, t->decl, v) : 0);

        for (i = 0; i < nf; i++)
            if (!omit_field(w, h->variant_field ? h->variant_field(h->self, t, v, i) : NULL))
                kept++;
        if (kept == 0)
            continue;
        if (kept == 1) {
            const Type *ft = NULL;
            const char *decl;

            for (i = 0; i < nf; i++) {
                const Type *cand = h->variant_field ? h->variant_field(h->self, t, v, i) : NULL;

                if (!omit_field(w, cand)) {
                    ft = cand;
                    break;
                }
            }
            decl = cty_decl(w, ft, esc_field(w, vn));
            if (!decl) {
                sb_free(&b);
                return false;
            }
            sb_printf(&b, "        %s;\n", decl);
        } else {
            sb_puts(&b, "        struct {\n");
            for (i = 0; i < nf; i++) {
                const Type *ft = h->variant_field ? h->variant_field(h->self, t, v, i) : NULL;
                char fname[16];
                const char *decl;

                if (omit_field(w, ft))
                    continue;
                snprintf(fname, sizeof fname, "f%u", i);
                decl = cty_decl(w, ft, fname);
                if (!decl) {
                    sb_free(&b);
                    return false;
                }
                sb_printf(&b, "            %s;\n", decl);
            }
            sb_printf(&b, "        } %s;\n", esc_field(w, vn));
        }
        members++;
    }
    if (members == 0)
        sb_puts(&b, "        uint8_t _dummy;\n");
    sb_puts(&b, "    } payload;\n");
    put_record_attr(w, t, attr, sizeof attr);
    sb_printf(&b, "}%s;\n", attr);
    cw_printf(w, CW_TYPES, "%s", sb_str(&b));
    sb_free(&b);
    return true;
}

static bool emit_adt_body(Cw *w, const Type *t, const char *tag) {
    uint32_t f = adt_flags(w, t);
    const TyHost *h = host_of(w);
    uint32_t nv, v;
    bool payload = false;

    if (f & ADF_OPAQUE)
        return true;
    if (f & ADF_HELD) {
        cw_include(w, "stdint.h", true);
        cw_printf(w, CW_TYPES, "struct %s { uint8_t _dummy; };\n", tag);
        return true;
    }
    if (f & ADF_STRUCT) {
        if (emit_atomic_struct(w, t, tag))
            return true;
        if (is_jmpbuf_adt(w, t))
            return emit_jmpbuf(w, tag);
        return emit_struct(w, t, tag, false);
    }
    if (f & ADF_UNION)
        return emit_struct(w, t, tag, true);
    if (f & ADF_ENUM) {
        nv = (h && h->nvariants) ? h->nvariants(h->self, t->decl) : 0;
        for (v = 0; v < nv; v++) {
            uint32_t nf = (h && h->variant_nfields) ? h->variant_nfields(h->self, t, v) : 0;
            uint32_t i;

            for (i = 0; i < nf; i++) {
                const Type *ft = h->variant_field ? h->variant_field(h->self, t, v, i) : NULL;

                if (!omit_field(w, ft))
                    payload = true;
            }
        }
        if (payload)
            return emit_payload_enum(w, t, tag);
        return emit_bare_enum(w, t, tag);
    }
    return true;
}

bool cty_agg_body(Cw *w, const Type *t, const char *tag) {
    char key[512];

    if (!w || !t || !tag)
        return false;
    if (t->kind == TY_ADT && is_cinc_type(t))
        return true;                    /* the cinclude'd header declares it */
    snprintf(key, sizeof key, "cty:def:%s", tag);
    if (!cw_once_shared(w, key))
        return true;
    if (t->kind == TY_TUPLE)
        return emit_tuple(w, t, tag);
    if (t->kind != TY_ADT)
        return true;
    cty_agg_forward(w, t, tag);
    return emit_adt_body(w, t, tag);
}

/* ---- wrapper typedefs (first use) ---- */

const char *cty_agg_array(Cw *w, const Type *t) {
    const Type *a[1];
    const ConstTerm *c[1];
    const char *name;
    uint64_t n = (t->len && t->len->k == CONST_VAL) ? t->len->val : 0;

    if (!w || !t || t->kind != TY_ARRAY)
        return NULL;
    a[0] = t->elem;
    c[0] = t->len;
    name = cty_helper_name(w, "array", a, 1, c, 1);
    if (!name)
        return NULL;
    if (!cw_once_shared(w, name))
        return name;
    cty_agg_forward(w, t, name);
    if (n == 0) {
        cw_include(w, "stdint.h", true);
        cw_printf(w, CW_TYPES, "typedef struct %s { uint8_t _dummy; } %s;\n", name, name);
    } else {
        char *mem = cty_decl_array_member(w, t->elem, n, "a");

        if (!mem)
            return NULL;
        cw_printf(w, CW_TYPES, "typedef struct %s { %s; } %s;\n", name, mem, name);
    }
    cty_layout_checks(w, t, name);
    return name;
}

const char *cty_agg_slice(Cw *w, const Type *t) {
    const Type *a[1];
    const char *name;
    char *ptr;

    if (!w || !t || (t->kind != TY_SLICE && t->kind != TY_SLICE_MUT))
        return NULL;
    a[0] = t->elem;
    name = cty_helper_name(w, "slice", a, 1, NULL, 0);
    if (!name)
        return NULL;
    if (!cw_once_shared(w, name))
        return name;
    cw_include(w, "stddef.h", true);
    cw_include(w, "stdint.h", true);
    ptr = cty_decl_ptr(w, t->elem, "ptr");
    if (!ptr)
        return NULL;
    cw_printf(w, CW_TYPES, "typedef struct %s { %s; size_t len; } %s;\n", name, ptr, name);
    cty_layout_checks(w, t, name);
    return name;
}

const char *cty_agg_tuple(Cw *w, const Type *t) {
    const char *name;

    if (!w || !t || t->kind != TY_TUPLE)
        return NULL;
    name = cty_helper_name(w, "tuple", t->kids, t->n, NULL, 0);
    if (!name)
        return NULL;
    if (!cw_once_shared(w, name))
        return name;
    cty_agg_forward(w, t, name);
    if (!emit_tuple(w, t, name))
        return NULL;
    cty_layout_checks(w, t, name);
    return name;
}

const char *cty_agg_closure(Cw *w, const Type *t) {
    const Type *a[1];
    const char *op, *name, *fn_decl;
    bool owned;

    if (!w || !t || !(t->kind == TY_REF || t->kind == TY_MUT ||
                      t->kind == TY_OWN || t->kind == TY_GC))
        return NULL;
    switch (t->kind) {
    case TY_REF: op = "closure_ref"; break;
    case TY_MUT: op = "closure_mut"; break;
    case TY_OWN: op = "closure_own"; break;
    default: op = "closure_gc"; break;
    }
    owned = (t->kind == TY_OWN || t->kind == TY_GC);
    a[0] = t->elem;
    name = cty_helper_name(w, op, a, 1, NULL, 0);
    if (!name)
        return NULL;
    if (!cw_once_shared(w, name))
        return name;
    cty_agg_forward(w, t, name);
    fn_decl = cty_closure_fn_decl(w, t->elem, "fn");
    if (!fn_decl)
        return NULL;
    cw_printf(w, CW_TYPES, "typedef struct %s { %s;", name, fn_decl);
    if (owned)
        cw_printf(w, CW_TYPES, " void (*drop)(void *);");
    cw_printf(w, CW_TYPES, " void *env; } %s;\n", name);
    cty_layout_checks(w, t, name);
    return name;
}
