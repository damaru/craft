#include "lower/consts.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "base/strbuf.h"
#include "ct/ct.h"
#include "sema/sema.h"
#include "lower/cconst.h"
#include "lower/cint.h"
#include "lower/ctype.h"
#include "lower/ctype_int.h"
#include "lower/lower.h"
#include "lower/mangle.h"
#include "lower/emit_int.h"
#include "lower/enum_c.h"
#include "lower/names.h"
#include "sema/enum_under.h"
#include "sema/typer.h"

/* lower constants: CtVal initialisers, statics, Q155/Q161. */

#define CONST_INIT_MAX 16
static ConstInitFn const_inits[CONST_INIT_MAX];
static size_t nconst_inits;

void lower_register_const_init(ConstInitFn fn) {
    size_t i;

    if (!fn)
        return;
    for (i = 0; i < nconst_inits; i++)
        if (const_inits[i] == fn)
            return;
    if (nconst_inits < CONST_INIT_MAX)
        const_inits[nconst_inits++] = fn;
}

bool const_try_registered(Emit *e, const HirExpr *init, const Type *ty) {
    size_t i;

    if (!e || !init || !ty || !e->cw)
        return false;
    for (i = nconst_inits; i > 0; i--)
        if (const_inits[i - 1](e, init, ty))
            return true;
    return false;
}

/* ---- Q161 floats ---- */

const char *const_float_lit(Cw *w, double v, bool is_f32) {
    char b[64];

    if (!w)
        return "0.0";
    cw_include(w, "craft_base.h", true);
    if (isnan(v)) {
        return is_f32 ? "SC_NAN_F32" : "SC_NAN_F64";
    }
    if (isinf(v)) {
        if (is_f32)
            return signbit(v) ? "(-SC_INF_F32)" : "SC_INF_F32";
        return signbit(v) ? "(-SC_INF_F64)" : "SC_INF_F64";
    }
    {
        int n = snprintf(b, sizeof b, "%a", v);

        if (n > 0 && is_f32 && (size_t)n + 1 < sizeof b) {
            b[n] = 'f';
            b[n + 1] = 0;
        }
    }
    return arena_strndup(cw_arena(w), b, strlen(b));
}

/* ---- static byte data ---- */

static const char *data_helper_name(Cw *w, const char *op, uint64_t h) {
    Mangler *m = mg_new(cw_arena(w));
    const char *name;

    mg_helper(m, op);
    mg_gen_begin(m);
    mg_arg_const(m, (int64_t)h, true);
    mg_gen_end(m);
    name = mg_finish(m);
    return arena_strndup(cw_arena(w), name, strlen(name));
}

static const char *bytes_static(Cw *w, const uint8_t *p, size_t n, bool nul) {
    uint64_t h = UINT64_C(1469598103934665603);
    size_t i, len = n + (nul ? 1 : 0);
    const char *name;
    Sb b = { 0 };
    const char *out;

    if (!w)
        return NULL;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= UINT64_C(1099511628211);
    }
    h ^= (uint64_t)len;
    h *= UINT64_C(1099511628211);
    name = data_helper_name(w, "data", h);
    if (!cw_once(w, name))
        return name;
    cw_include(w, "stdint.h", true);
    for (i = 0; i < len; i++) {
        uint8_t c = i < n ? p[i] : 0;

        if (i)
            sb_puts(&b, ", ");
        sb_printf(&b, "0x%02x", (unsigned)c);
    }
    /* The byte array precedes every declaration that references it. The const
       initialiser is written into CW_DATA while the const declaration itself
       is open, so a helper emitted into CW_DATA would split that declaration;
       CW_HELPERS is written before CW_DATA and keeps the helper intact. */
    cw_printf(w, CW_HELPERS, "static const uint8_t %s[%zu] = { %s };\n",
              name, len ? len : 1, sb_str(&b)[0] ? sb_str(&b) : "0");
    sb_free(&b);
    out = arena_strndup(cw_arena(w), name, strlen(name));
    return out;
}

const char *const_bytes_static(Cw *w, const uint8_t *p, size_t n, bool nul) {
    return bytes_static(w, p, n, nul);
}

/* ---- Q155 interior mutability ---- */

static bool name_closed_interior(Cw *w, const void *decl) {
    static const char *const names[] = {
        "Atomic", "Mutex", "RwLock", "Condvar", "Cell", "RefCell", "Dyn",
        "Task", "Channel", "Arena", "Rc", "Arc", "Weak", "ArcWeak",
        "Logger", "Signals"
    };
    const TyHost *h = w && cw_tyctx(w) ? tyctx_host(cw_tyctx(w)) : NULL;
    const char *s;
    Sym nm;
    size_t i;

    if (!h || !h->name)
        return false;
    nm = h->name(h->self, decl);
    if (!nm)
        return false;
    s = tyctx_sym_str(cw_tyctx(w), nm);
    if (!s)
        return false;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(s, names[i]) == 0)
            return true;
    return false;
}

static bool im_walk(Cw *w, const Type *t, const Type **path, int depth) {
    const TyHost *h = w && cw_tyctx(w) ? tyctx_host(cw_tyctx(w)) : NULL;
    const Type *p = t ? ty_prune(t) : NULL;
    int i;
    uint32_t k, nv, v;

    if (!p || depth > 64)
        return false;
    for (i = 0; i < depth; i++)
        if (path[i] == p)
            return false;
    path[depth] = p;
    switch (p->kind) {
    case TY_GC:
        return true;
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
    case TY_VEC:
        return im_walk(w, p->elem, path, depth + 1);
    case TY_TUPLE:
        for (k = 0; k < p->n; k++)
            if (im_walk(w, p->kids[k], path, depth + 1))
                return true;
        return false;
    case TY_ADT: {
        uint32_t f = (h && h->flags && p->decl) ? h->flags(h->self, p->decl, NULL) : 0;

        if (f & ADF_HELD)
            return false;
        if (f & ADF_GC_CARRYING)
            return true;
        if (name_closed_interior(w, p->decl))
            return true;
        if (!h)
            return false;
        if (f & ADF_ENUM) {
            nv = h->nvariants ? h->nvariants(h->self, p->decl) : 0;
            for (v = 0; v < nv; v++) {
                uint32_t nf = h->variant_nfields ? h->variant_nfields(h->self, p, v) : 0;

                for (k = 0; k < nf; k++)
                    if (im_walk(w, h->variant_field(h->self, p, v, k), path, depth + 1))
                        return true;
            }
        } else if (f & (ADF_STRUCT | ADF_UNION)) {
            uint32_t nf = h->nfields ? h->nfields(h->self, p) : 0;

            for (k = 0; k < nf; k++)
                if (im_walk(w, h->field(h->self, p, k), path, depth + 1))
                    return true;
        }
        return false;
    }
    case TY_DYN:
        for (k = 0; k < p->n; k++)
            if (im_walk(w, p->kids[k], path, depth + 1))
                return true;
        return false;
    default:
        return false;
    }
}

bool const_type_interior(Cw *w, const Type *t) {
    const Type *path[80];

    return im_walk(w, t, path, 0);
}

/* Emit the extern declaration a cross-unit reference to a public top-level
   const/var needs. Definitions live once in the declaring unit (with
   external linkage for pub items); references in other units spell the
   storage qualifier the same way const_static_decl does. */
void emit_global_ref(Emit *e, const HirDef *d) {
    Cw *w;
    const Type *ty;
    const char *tn, *nm;
    char key[300];
    bool is_const;

    if (!e || !e->cw || !d || !e->hu || d->unit == e->hu)
        return;
    if (d->kind != DK_CONST && d->kind != DK_VAR)
        return;
    if (!(d->flags & DF_PUB) || (d->flags & DF_FOREIGN))
        return;
    w = e->cw;
    ty = d->ty ? d->ty : (d->as.cnst.ty ? d->as.cnst.ty->ty : NULL);
    if (!ty)
        return;
    tn = cty_name(w, ty);
    nm = name_def(e, d);
    if (!tn || !nm || !*nm)
        return;
    snprintf(key, sizeof key, "extg:%s", nm);
    if (!cw_once_shared(w, key))
        return;
    is_const = (d->kind == DK_CONST) && !const_type_interior(w, ty);
    cw_printf(w, CW_FOREIGN, "extern %s%s %s;\n", is_const ? "const " : "", tn, nm);
}

/* ---- CtVal initialisers ---- */

static const Type *written_underlying(Cw *w, const Type *t) {
    const TyHost *h = w && cw_tyctx(w) ? tyctx_host(cw_tyctx(w)) : NULL;
    const Type *u;

    if (!h || !h->enum_underlying || !t || !t->decl)
        return NULL;
    u = h->enum_underlying(h->self, t->decl);
    u = u ? ty_prune(u) : NULL;
    return (u && u->kind == TY_PRIM && u->prim != P_VOID) ? u : NULL;
}

static IntKind ik_of_type(Cw *w, const Type *t, const CtVal *v) {
    const Type *p = t ? ty_prune(t) : NULL;

    if (p && p->kind == TY_PRIM) {
        IntKind k = enum_ik_of(p);

        if (k != IK_COUNT)
            return k;
    }
    (void)w;
    if (v) {
        bool sgn = v->sgn;
        int bits = v->bits;

        switch (bits) {
        case 8: return sgn ? IK_I8 : IK_U8;
        case 16: return sgn ? IK_I16 : IK_U16;
        case 64: return sgn ? IK_I64 : IK_U64;
        default: return sgn ? IK_I32 : IK_U32;
        }
    }
    return IK_I32;
}

static bool cty_omit(Cw *w, const Type *t) {
    const TyHost *h = w && cw_tyctx(w) ? tyctx_host(cw_tyctx(w)) : NULL;
    const Type *p = t ? ty_prune(t) : NULL;

    if (!p)
        return true;
    if (p->kind == TY_PRIM && p->prim == P_VOID)
        return true;
    if (h && h->flags && p->kind == TY_ADT && p->decl)
        return (h->flags(h->self, p->decl, NULL) & ADF_HELD) != 0;
    return false;
}

static const char *dup_sb(Cw *w, Sb *b) {
    const char *r = arena_strndup(cw_arena(w), sb_str(b), sb_len(b));

    sb_free(b);
    return r;
}

static const char *cval_init(Cw *w, const CtVal *v, const Type *ty, int depth);

static const char *cval_bytes_init(Cw *w, const uint8_t *p, size_t n, const Type *ty) {
    if (ty && ty->kind == TY_STR) {
        const char *nm = bytes_static(w, p, n, true);
        Sb b = { 0 };

        if (!nm)
            return NULL;
        sb_printf(&b, "{ .ptr = (const char *)%s, .len = %zu }", nm, n);
        return dup_sb(w, &b);
    }
    if (ty && (ty->kind == TY_SLICE || ty->kind == TY_SLICE_MUT)) {
        const char *nm = bytes_static(w, p, n, false);
        Sb b = { 0 };

        if (!nm)
            return NULL;
        sb_printf(&b, "{ .ptr = (uint8_t *)%s, .len = %zu }", nm, n);
        return dup_sb(w, &b);
    }
    if (ty && ty->kind == TY_ARRAY) {
        uint64_t alen = (ty->len && ty->len->k == CONST_VAL) ? ty->len->val : 0;
        Sb b = { 0 };
        size_t i;

        if (alen == 0)
            return arena_strndup(cw_arena(w), "{ ._dummy = 0 }", 15);
        sb_puts(&b, "{ .a = {");
        for (i = 0; i < n && i < (size_t)alen; i++)
            sb_printf(&b, "%s0x%02x", i ? ", " : " ", (unsigned)p[i]);
        sb_puts(&b, " } }");
        return dup_sb(w, &b);
    }
    {
        Sb b = { 0 };
        size_t i;

        sb_putc(&b, '{');
        for (i = 0; i < n; i++)
            sb_printf(&b, "%s0x%02x", i ? ", " : " ", (unsigned)p[i]);
        sb_putc(&b, '}');
        return dup_sb(w, &b);
    }
}

static const char *cval_str_init(Cw *w, const char *p, size_t n, const Type *ty) {
    return cval_bytes_init(w, (const uint8_t *)(p ? p : ""), n, ty);
}

static const char *cval_seq_init(Cw *w, const CtVal *v, const Type *ty, int depth) {
    Sb b = { 0 };
    uint32_t i, n = (uint32_t)v->as.arr.n;

    if (ty && (ty->kind == TY_SLICE || ty->kind == TY_SLICE_MUT)) {
        const Type *elem = ty->elem;
        const char *name;
        char *decl;
        Sb list = { 0 };
        const char *arr_name;

        for (i = 0; i < n; i++) {
            const char *ei = cval_init(w, &v->as.arr.v[i], elem, depth + 1);

            if (!ei) {
                sb_free(&list);
                sb_free(&b);
                return NULL;
            }
            if (i)
                sb_puts(&list, ", ");
            sb_puts(&list, ei);
        }
        {
            uint64_t h = UINT64_C(1469598103934665603) ^ n;
            uint32_t hi;

            for (hi = 0; hi < n; hi++) {
                const CtVal *el = &v->as.arr.v[hi];

                h ^= (uint64_t)el->k;
                h *= UINT64_C(1099511628211);
                if (el->k == CV_INT) {
                    h ^= (el->sgn ? (uint64_t)el->as.i : el->as.u);
                    h *= UINT64_C(1099511628211);
                } else if (el->k == CV_BOOL) {
                    h ^= el->as.b ? 1u : 0u;
                    h *= UINT64_C(1099511628211);
                } else if (el->k == CV_CHAR) {
                    h ^= el->as.ch;
                    h *= UINT64_C(1099511628211);
                }
            }
            arr_name = data_helper_name(w, "sdat", h);
        }
        if (cw_once(w, arr_name)) {
            decl = cty_decl_array_member(w, elem, n ? n : 1, arr_name);
            if (!decl) {
                sb_free(&list);
                sb_free(&b);
                return NULL;
            }
            /* Same lazy helper-array rule as bytes_static: emit into the
               earlier section so it cannot split a declaration being
               written to CW_DATA. */
            cw_printf(w, CW_HELPERS, "static const %s = { %s };\n",
                      decl, n ? sb_str(&list) : "0");
        }
        sb_free(&list);
        name = cty_name(w, elem);
        if (!name)
            return NULL;
        sb_printf(&b, "{ .ptr = (%s *)%s, .len = %u }", name, arr_name, (unsigned)n);
        return dup_sb(w, &b);
    }
    if (ty && ty->kind == TY_TUPLE) {
        uint32_t kept = 0;

        sb_puts(&b, "{");
        for (i = 0; i < ty->n; i++) {
            const char *ei;
            const char *sep;

            if (cty_omit(w, ty->kids[i]))
                continue;
            if (i >= n)
                break;
            ei = cval_init(w, &v->as.arr.v[i], ty->kids[i], depth + 1);
            if (!ei) {
                sb_free(&b);
                return NULL;
            }
            sep = kept ? ", " : " ";
            sb_printf(&b, "%s._%u = %s", sep, (unsigned)i, ei);
            kept++;
        }
        if (kept == 0)
            sb_puts(&b, " ._dummy = 0");
        sb_puts(&b, " }");
        return dup_sb(w, &b);
    }
    if (ty && ty->kind == TY_ARRAY) {
        const Type *elem = ty->elem;
        uint64_t alen = (ty->len && ty->len->k == CONST_VAL) ? ty->len->val : 0;

        if (alen == 0)
            return arena_strndup(cw_arena(w), "{ ._dummy = 0 }", 15);
        sb_puts(&b, "{ .a = {");
        for (i = 0; i < n && i < alen; i++) {
            const char *ei = cval_init(w, &v->as.arr.v[i], elem, depth + 1);

            if (!ei) {
                sb_free(&b);
                return NULL;
            }
            sb_printf(&b, "%s%s", i ? ", " : " ", ei);
        }
        sb_puts(&b, " } }");
        return dup_sb(w, &b);
    }
    /* Untyped sequence: positional braces. */
    sb_putc(&b, '{');
    for (i = 0; i < n; i++) {
        const char *ei = cval_init(w, &v->as.arr.v[i], NULL, depth + 1);

        if (!ei) {
            sb_free(&b);
            return NULL;
        }
        sb_printf(&b, "%s%s", i ? ", " : " ", ei);
    }
    sb_puts(&b, " }");
    return dup_sb(w, &b);
}

static uint32_t agg_nfields(Cw *w, const Type *ty, const HirDef *def,
                            const char **names, const Type **types, uint32_t cap) {
    TyCtx *tc = w ? cw_tyctx(w) : NULL;
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    uint32_t i, n = 0;

    if (ty && ty->kind == TY_ADT && h && h->nfields && h->field) {
        n = h->nfields(h->self, ty);
        for (i = 0; i < n && i < cap; i++) {
            Sym s = h->field_name ? h->field_name(h->self, ty->decl, i) : 0;

            names[i] = s ? tyctx_sym_str(tc, s) : "";
            types[i] = h->field(h->self, ty, i);
        }
        return n < cap ? n : cap;
    }
    if (def && (def->kind == DK_STRUCT || def->kind == DK_UNION)) {
        n = def->as.agg.fields.n;
        for (i = 0; i < n && i < cap; i++) {
            HirDef *fd = def->as.agg.fields.v[i];
            const Type *ft = fd ? fd->ty : NULL;

            names[i] = fd && fd->name ? intern_str_any(fd->name) : "";
            if (!ft && fd && fd->as.field.ty)
                ft = fd->as.field.ty->ty;
            types[i] = ft;
        }
        return n < cap ? n : cap;
    }
    return 0;
}

static const char *cval_struct_init(Cw *w, const CtVal *v, const Type *ty, int depth) {
    const HirDef *def = v->as.agg.def;
    const char *names[64];
    const Type *types[64];
    uint32_t nf = agg_nfields(w, ty, def, names, types, 64);
    uint32_t i, kept = 0;
    uint32_t have = (uint32_t)v->as.agg.n;
    Sb b = { 0 };

    sb_putc(&b, '{');
    for (i = 0; i < nf; i++) {
        const char *ei, *fn;
        const char *sep;

        if (cty_omit(w, types[i]))
            continue;
        if (i >= have)
            continue;
        ei = cval_init(w, &v->as.agg.v[i], types[i], depth + 1);
        if (!ei) {
            sb_free(&b);
            return NULL;
        }
        fn = cname_escape(cw_arena(w), names[i] && names[i][0] ? names[i] : "_", NULL);
        sep = kept ? ", " : " ";
        sb_printf(&b, "%s.%s = %s", sep, fn, ei);
        kept++;
    }
    if (kept == 0)
        sb_puts(&b, " ._dummy = 0");
    sb_puts(&b, " }");
    return dup_sb(w, &b);
}

static const char *cval_enum_init(Cw *w, const CtVal *v, const Type *ty, int depth) {
    const HirDef *en = v->as.agg.def;
    const HirDef *var = NULL;
    const TyHost *h = w && cw_tyctx(w) ? tyctx_host(cw_tyctx(w)) : NULL;
    const Type *under = NULL;
    uint32_t nv = en && en->kind == DK_ENUM ? en->as.en.variants.n : 0;
    uint32_t vi = v->as.agg.variant;
    uint64_t disc = vi;
    bool payload = false, has_payload_storage = false;
    const char *taglit;
    const char *tagty;
    Sb b = { 0 };
    uint32_t i, nf = 0, kept = 0;

    if (!en || en->kind != DK_ENUM || vi >= nv)
        return NULL;
    var = en->as.en.variants.v[vi];
    if (var && var->as.variant.has_disc)
        disc = var->as.variant.disc;
    else if (h && h->variant_disc && ty && ty->kind == TY_ADT)
        (void)h->variant_disc(h->self, ty->decl, vi, &disc);
    if (ty && ty->kind == TY_ADT) {
        under = written_underlying(w, ty);
        if (!under && h) {
            PrimKind up = enum_under_prim_type(h, ty);

            if (up != P_VOID && cw_tyctx(w))
                under = ty_prim(cw_tyctx(w), up);
        }
    } else if (h && h->enum_underlying) {
        const Type *u = h->enum_underlying(h->self, en);

        u = u ? ty_prune(u) : NULL;
        if (u && u->kind == TY_PRIM && u->prim != P_VOID)
            under = u;
    }
    if (var && var->as.variant.payload.n)
        payload = true;
    if (!payload) {
        for (i = 0; i < nv; i++)
            if (en->as.en.variants.v[i]->as.variant.payload.n)
                payload = true;
    }
    if (under) {
        taglit = enum_disc_lit(w, under, disc);
        tagty = cty_name(w, under);
    } else {
        IntKind ik;

        if (!payload) {
            taglit = cint_lit(w, IK_I32, enum_disc_mag(disc, (int64_t)disc < 0),
                              (int64_t)disc < 0);
            return taglit;
        }
        if (nv <= 256)
            ik = IK_U8;
        else if (nv <= 65536)
            ik = IK_U16;
        else
            ik = IK_U32;
        taglit = cint_lit(w, ik, enum_disc_mag(disc, (int64_t)disc < 0),
                          (int64_t)disc < 0);
        tagty = nv <= 256 ? "uint8_t" : (nv <= 65536 ? "uint16_t" : "uint32_t");
    }
    if (!taglit || !tagty)
        return NULL;
    if (!payload)
        return taglit;
    (void)tagty;
    if (var && var->as.variant.payload.n) {
        const Type *types[64];
        const char *vname = var->name ? intern_str_any(var->name) : "_";

        /* Payload types from the variant declaration; substitute via ty host
         * when the enum is instantiated. */
        nf = var->as.variant.payload.n;
        for (i = 0; i < nf; i++) {
            HirTy *ht = var->as.variant.payload.v[i];
            types[i] = ht ? ht->ty : NULL;
        }
        if (ty && ty->kind == TY_ADT && h && h->variant_nfields && h->variant_field) {
            nf = h->variant_nfields(h->self, ty, vi);
            for (i = 0; i < nf && i < 64; i++)
                types[i] = h->variant_field(h->self, ty, vi, i);
        }
        for (i = 0; i < nf; i++)
            if (!cty_omit(w, types[i]))
                has_payload_storage = true;
        if (has_payload_storage) {
            Sb pb = { 0 };
            const char *single_ei = NULL;

            for (i = 0; i < nf && i < 64; i++) {
                const char *ei;

                if (cty_omit(w, types[i]))
                    continue;
                if (i >= v->as.agg.n)
                    continue;
                ei = cval_init(w, &v->as.agg.v[i], types[i], depth + 1);
                if (!ei) {
                    sb_free(&pb);
                    sb_free(&b);
                    return NULL;
                }
                if (!kept)
                    single_ei = ei;
                sb_printf(&pb, "%s._%u = %s", kept ? ", " : " ", (unsigned)i, ei);
                kept++;
            }
            if (kept == 1 && single_ei)
                sb_printf(&b, "{ .tag = %s, .payload = { .%s = %s } }", taglit,
                          cname_escape(cw_arena(w), vname, NULL), single_ei);
            else
                sb_printf(&b, "{ .tag = %s, .payload = { .%s = { %s } } }", taglit,
                          cname_escape(cw_arena(w), vname, NULL), sb_str(&pb));
            sb_free(&pb);
            return dup_sb(w, &b);
        }
    }
    sb_printf(&b, "{ .tag = %s }", taglit);
    return dup_sb(w, &b);
}

static const char *cval_init(Cw *w, const CtVal *v, const Type *ty, int depth) {
    if (!w || depth > 64)
        return NULL;
    if (!v)
        return "0";
    switch (v->k) {
    case CV_BOOL:
        cw_include(w, "stdbool.h", true);
        return v->as.b ? "true" : "false";
    case CV_INT: {
        IntKind k = ik_of_type(w, ty, v);
        bool neg = v->sgn && v->as.i < 0;
        uint64_t mag = neg ? (uint64_t)0 - (uint64_t)v->as.i
                           : (v->sgn ? (uint64_t)v->as.i : v->as.u);

        return cint_lit(w, k, mag, neg);
    }
    case CV_CHAR:
        return cint_lit(w, IK_CHAR, v->as.ch, false);
    case CV_FLOAT: {
        const Type *pt = ty ? ty_prune(ty) : NULL;
        bool is_f32 = pt && pt->kind == TY_PRIM && pt->prim == P_F32;

        return const_float_lit(w, v->as.f, is_f32);
    }
    case CV_STR:
        return cval_str_init(w, v->as.s.p, v->as.s.n, ty);
    case CV_BYTES:
        return cval_bytes_init(w, (const uint8_t *)(v->as.s.p ? v->as.s.p : ""),
                               v->as.s.n, ty);
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE:
        return cval_seq_init(w, v, ty, depth);
    case CV_STRUCT:
        return cval_struct_init(w, v, ty, depth);
    case CV_ENUM:
        return cval_enum_init(w, v, ty, depth);
    default:
        return NULL;
    }
}

const char *const_cval_init(Cw *w, const CtVal *v, const Type *ty) {
    return cval_init(w, v, ty, 0);
}

/* Fallback static C99 initialiser from HIR for non-scalar-CtVal constants
   (e.g. function-pointer tables `const TBL: [2]( -> i32) = [f1, f2]`,
   pointer arrays `[null, null]`, or address-of statics). */
static const char *hir_static_init(Emit *e, const HirExpr *ex, const Type *ty, int depth) {
    Cw *w;
    uint32_t k;

    if (!e || !e->cw || !ex || depth > 32)
        return NULL;
    w = e->cw;
    ty = ty ? ty_prune(ty) : (lv_expr_type(ex) ? ty_prune(lv_expr_type(ex)) : NULL);
    k = lv_expr_kind(ex);
    if (k == HK_COERCE)
        return hir_static_init(e, lv_expr_co_operand(ex), ty, depth + 1);
    switch (k) {
    case HX_NULL:
        cw_include(w, "stddef.h", true);
        return "NULL";
    case HX_BOOL:
        cw_include(w, "stdbool.h", true);
        return lv_expr_bool(ex) ? "true" : "false";
    case HX_INT: {
        IntKind ik = ik_of_type(w, ty, NULL);
        int64_t iv = lv_expr_int(ex);
        bool neg = lv_expr_int_signed(ex) && iv < 0;
        uint64_t mag = neg ? (uint64_t)0 - (uint64_t)iv : (uint64_t)iv;
        return cint_lit(w, ik, mag, neg);
    }
    case HX_CHAR:
        return cint_lit(w, IK_CHAR, lv_expr_char(ex), false);
    case HX_UNARY: {
        if (lv_expr_op(ex) != UN_NEG)
            return NULL;
        {
            const char *inner = hir_static_init(e, lv_expr_a(ex), ty, depth + 1);
            Sb b = { 0 };

            if (!inner)
                return NULL;
            sb_printf(&b, "(-(%s))", inner);
            return dup_sb(w, &b);
        }
    }
    case HX_FLOAT: {
        Sema *sem = emitx_sema(e);
        const Type *pt = ty ? ty_prune(ty) : NULL;
        bool is_f32 = pt && pt->kind == TY_PRIM && pt->prim == P_F32;
        uint64_t bits = 0;

        if (sem && ct_fold_float(sem, ex, is_f32 ? 32 : 64, &bits) == 0) {
            double dv = 0.0;

            if (is_f32) {
                uint32_t u = (uint32_t)bits;
                float f;

                memcpy(&f, &u, sizeof f);
                dv = (double)f;
            } else {
                memcpy(&dv, &bits, sizeof dv);
            }
            return const_float_lit(w, dv, is_f32);
        }
        return lv_expr_float(ex);
    }
    case HX_STR: {
        const uint8_t *sp = NULL;
        size_t sl = 0;

        sp = lv_expr_str(ex, &sl);
        return cval_str_init(w, sp ? (const char *)sp : "", sl, ty);
    }
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *def = lv_expr_def(ex);
        if (!def)
            return NULL;
        if (def->kind == DK_FN || def->kind == DK_METHOD || def->kind == DK_FOREIGN_FN)
            return name_def(e, def);
        return NULL;
    }
    case HX_CAST: {
        const char *inner = hir_static_init(e, lv_expr_a(ex), NULL, depth + 1);
        const char *ct = ty ? cty_name(w, ty) : NULL;
        Sb b = { 0 };

        if (!inner || !ct)
            return NULL;
        sb_printf(&b, "((%s)(%s))", ct, inner);
        return dup_sb(w, &b);
    }
    case HX_ARRAY: {
        uint32_t n = 0;
        const HirExpr *const *elems = lv_expr_list(ex, &n);
        const Type *elem_ty = (ty && ty->kind == TY_ARRAY) ? ty->elem : NULL;
        Sb b = { 0 };

        if (n == 0)
            return arena_strndup(cw_arena(w), "{ ._dummy = 0 }", 15);
        sb_puts(&b, (ty && ty->kind == TY_ARRAY) ? "{ .a = {" : "{");
        for (uint32_t i = 0; i < n; i++) {
            const char *ei = hir_static_init(e, elems[i], elem_ty, depth + 1);
            if (!ei) {
                sb_free(&b);
                return NULL;
            }
            sb_printf(&b, "%s%s", i ? ", " : " ", ei);
        }
        sb_puts(&b, (ty && ty->kind == TY_ARRAY) ? " } }" : " }");
        return dup_sb(w, &b);
    }
    case HX_TUPLE: {
        uint32_t n = 0;
        const HirExpr *const *elems = lv_expr_list(ex, &n);
        Sb b = { 0 };

        sb_putc(&b, '{');
        for (uint32_t i = 0; i < n; i++) {
            const Type *et = (ty && ty->kind == TY_TUPLE && i < ty->n) ? ty->kids[i] : NULL;
            const char *ei = hir_static_init(e, elems[i], et, depth + 1);
            if (!ei) {
                sb_free(&b);
                return NULL;
            }
            sb_printf(&b, "%s%s", i ? ", " : " ", ei);
        }
        sb_puts(&b, " }");
        return dup_sb(w, &b);
    }
    default:
        return NULL;
    }
}

/* ---- top-level const / var definitions ---- */

const char *const_static_decl(Emit *e, const HirDef *d) {
    Cw *w;
    const Type *ty;
    const char *tn, *nm, *init;
    bool is_pub_ext, interior, is_const;
    const CtVal *v;

    if (!e || !e->cw || !d)
        return NULL;
    w = e->cw;
    init = NULL;
    if (d->kind != DK_CONST && d->kind != DK_VAR)
        return NULL;
    ty = d->ty ? d->ty : (d->as.cnst.ty ? d->as.cnst.ty->ty : NULL);
    if (!ty)
        return NULL;
    tn = cty_name(w, ty);
    if (!tn)
        return NULL;
    nm = name_def(e, d);
    if (!nm || !nm[0])
        return NULL;
    /* A public constant/variable is an external symbol: another unit may
       reference it and emits its own extern declaration at the use site. */
    is_pub_ext = (d->flags & DF_PUB) != 0;
    interior = const_type_interior(w, ty);
    is_const = (d->kind == DK_CONST) && !interior;
    cw_line(w, CW_DATA, d->pos);
    cw_printf(w, CW_DATA, "%s%s%s %s",
              is_pub_ext ? "" : "static ",
              is_const ? "const " : "",
              tn, nm);
    v = d->as.cnst.cval;
    if (d->kind == DK_VAR && v == NULL && d->as.cnst.init == NULL) {
        cw_printf(w, CW_DATA, ";\n");       /* zero-initialised static */
        return nm;
    }
    cw_printf(w, CW_DATA, " = ");
    if (d->as.cnst.init != NULL && const_try_registered(e, d->as.cnst.init, ty)) {
        /* The callback wrote the initialiser text into CW_DATA. */
        cw_printf(w, CW_DATA, ";\n");
        return nm;
    }
    if (!v && d->as.cnst.init != NULL && d->kind == DK_VAR) {
        HirDef tmp = *d;
        const CtVal *tv = NULL;
        Sema *sem = emitx_sema(e);

        tmp.kind = DK_CONST;
        if (sem && ct_eval_const(sem, &tmp, &tv) == 0 && tv)
            v = tv;
    }
    if (!v && d->as.cnst.init != NULL && ty_prune(ty) &&
        ty_prune(ty)->kind == TY_PRIM) {
        PrimKind pk = (PrimKind)ty_prune(ty)->prim;

        if (pk == P_F32 || pk == P_F64) {
            Sema *sem = emitx_sema(e);
            uint64_t bits = 0;

            if (sem && ct_fold_float(sem, d->as.cnst.init, pk == P_F32 ? 32 : 64,
                                     &bits) == 0) {
                double dv = 0.0;

                if (pk == P_F32) {
                    uint32_t u = (uint32_t)bits;
                    float f;

                    memcpy(&f, &u, sizeof f);
                    dv = (double)f;
                } else {
                    memcpy(&dv, &bits, sizeof dv);
                }
                init = const_float_lit(w, dv, pk == P_F32);
            }
        }
    }
    if (!init)
        init = v ? const_cval_init(w, v, ty) : NULL;
    if (!init && d->as.cnst.init != NULL)
        init = hir_static_init(e, d->as.cnst.init, ty, 0);
    if (!init) {
        cw_printf(w, CW_DATA, "0;\n");
        return NULL;
    }
    cw_printf(w, CW_DATA, "%s;\n", init);
    return nm;
}
