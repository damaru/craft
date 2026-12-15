#include "lower/emit.h"

#include <inttypes.h>
#include <string.h>

#include "lower/ctype.h"
#include "lower/enum_c.h"
#include "sema/typer.h"

/* n1a: enum variant construction in expression position.  The emitted shape
   is the same one emit_type.c/layout_enum.c laid out:

       payload enum:  ((Tag){ .tag = (uint8_t)<disc>,
                              .payload = { .<Variant> = <value> } })
       bare enum:     ((Tag)Tag_<Variant>)

   The tag is the numeric discriminant, never the symbolic Tag_<Variant>
   spelling: a payload enum emits no such constant, so only the value that
   layout_enum placed in the `tag` field is guaranteed to exist. */

static const TyHost *host_of(const EmitCx *cx) {
    return (cx && cx->tctx) ? tyctx_host(cx->tctx) : NULL;
}

static const char *sym_of(const EmitCx *cx, Sym s) {
    if (!cx || !cx->tctx || s == 0)
        return "";
    return tyctx_sym_str(cx->tctx, s);
}

static const char *tag_ctype(uint32_t nv) {
    if (nv <= 256)
        return "uint8_t";
    if (nv <= 65536)
        return "uint16_t";
    return "uint32_t";
}

static bool bare_enum(const TyHost *h, const Type *et, uint32_t nv) {
    uint32_t v;

    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, et, v) != 0)
            return false;
    return true;
}

/* LE-C2: a payload value is a value, so it is rendered by the one expression
   dispatcher every other value goes through (`emit_text`, the public wrapper
   for ex()).  The payload position has no rules of its own; the aggregate
   text builder that used to stand here printed an HX_LOCAL by its *source
   spelling* (`.Num = y` for a local the C declares as `l_y`) and an HX_STR as
   a bare C string (`.Text = "hi"` for a `sc_str` field), neither of which is
   the value.  A nested variant now reaches ex_variant through the same chain
   and still gets the numeric tag. */
static bool put_value(EmitCx *cx, Sb *b, const HirExpr *e) {
    const char *s;

    if (!e)
        return false;
    s = emit_text(cx, e);
    if (!s)
        return false;
    sb_puts(b, s);
    return true;
}

static const char *ret_dup(EmitCx *cx, Sb *b) {
    const char *s = arena_strndup(cw_arena(cx->w), sb_str(b), strlen(sb_str(b)));

    sb_free(b);
    return s;
}

const char *ex_variant(EmitCx *cx, const HirExpr *e) {
    const TyHost *h;
    const Type *et, *under;
    const void *decl;
    const HirExpr *const *args = NULL;
    const char *tag, *vn, *tagty;
    uint32_t k, nv, idx, nf, na = 0, i;
    uint64_t disc = 0;
    Sb b;

    if (!cx || !cx->w || !cx->tctx || !e)
        return NULL;
    h = host_of(cx);
    if (!h || !h->nvariants || !h->variant_name || !h->variant_nfields)
        return NULL;

    k = lv_expr_kind(e);
    et = lv_expr_type(e);
    if (k == HK_VARIANT) {
        const HirCore *core = lv_expr_core(e);

        if (!core || core->kind != HK_VARIANT)
            return NULL;
        decl = core->u.variant.decl;
        idx = core->u.variant.variant;
        args = lv_expr_list(e, &na);
    } else if (k == HX_DEF || k == HX_QUAL) {
        const HirDef *d = lv_expr_def(e);
        const char *want;
        bool found = false;

        if (!d || lv_def_kind(d) != DK_VARIANT || lv_ty_kind(et) != TY_ADT)
            return NULL;
        decl = lv_ty_adt_decl(et);
        want = lv_def_text(cx->tctx, d);
        idx = 0;
        nv = h->nvariants(h->self, decl);
        for (i = 0; i < nv; i++) {
            const char *cand = sym_of(cx, h->variant_name(h->self, decl, i));

            if (want[0] != 0 && strcmp(cand, want) == 0) {
                idx = i;
                found = true;
                break;
            }
        }
        if (!found)
            return NULL;
    } else {
        return NULL;
    }

    if (lv_ty_kind(et) != TY_ADT || decl == NULL)
        return NULL;
    tag = ctype_adt_tag(cx->w, et);
    if (tag == NULL)
        return NULL;
    nv = h->nvariants(h->self, decl);
    if (idx >= nv)
        return NULL;
    vn = sym_of(cx, h->variant_name(h->self, decl, idx));
    if (vn[0] == 0)
        return NULL;

    under = enum_underlying_ty(cx->tctx, h, et);
    b = (Sb){ 0 };
    if (h->variant_disc != NULL && h->variant_disc(h->self, decl, idx, &disc))
        ;
    else
        disc = idx;
    if (bare_enum(h, et, nv)) {
        /* Q200 / ISS-207: a `: T` enum is a typedef of T', so a variant is
           its literal value cast to T' (generated code never needs the C
           enum member).  Without `: T` the C enum member stays. */
        if (under != NULL) {
            const char *lit = enum_disc_lit(cx->w, under, disc);

            if (lit == NULL)
                return NULL;
            sb_puts(&b, lit);
            return ret_dup(cx, &b);
        }
        sb_printf(&b, "((%s)%s_%s)", tag, tag, vn);
        return ret_dup(cx, &b);
    }

    tagty = under ? ctype_of(cx->w, under) : tag_ctype(nv);
    if (tagty == NULL) {
        sb_free(&b);
        return NULL;
    }
    if (under != NULL) {
        const char *lit = enum_disc_lit(cx->w, under, disc);

        if (lit == NULL) {
            sb_free(&b);
            return NULL;
        }
        sb_printf(&b, "((%s){ .tag = %s", tag, lit);
    } else {
        sb_printf(&b, "((%s){ .tag = (%s)%" PRIu64, tag, tagty, disc);
    }
    nf = h->variant_nfields(h->self, et, idx);
    if (nf > 0) {
        sb_printf(&b, ", .payload = { .%s = ", vn);
        if (nf == 1) {
            if (!put_value(cx, &b, na > 0 ? args[0] : NULL)) {
                sb_free(&b);
                return NULL;
            }
        } else {
            sb_puts(&b, "{");
            for (i = 0; i < nf; i++) {
                sb_printf(&b, "%s .f%u = ", i == 0 ? "" : ",", i);
                if (!put_value(cx, &b, i < na ? args[i] : NULL)) {
                    sb_free(&b);
                    return NULL;
                }
            }
            sb_puts(&b, " }");
        }
        sb_puts(&b, " }");
    }
    sb_puts(&b, " })");
    return ret_dup(cx, &b);
}
