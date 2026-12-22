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

/* Q127 / ISS-207: the plain-enum associated function `E.from_int(n)` lowers
   to a call of a generated static inline helper, one per (enum, argument
   type), emitted once through cw_once.  There is no runtime helper for
   Option: Option is a payload enum (prelude core.craft, None = 0, Some = 1), so
   the helper returns the same compound literal ex_variant writes for an
   Option value.

   The argument is any integer type, so the test compares mathematical
   values, not truncated bit patterns: a signed argument is widened to
   int64_t, an unsigned one to uint64_t, and a discriminant whose value does
   not fit that domain is dropped (it can never match).  A `: i8` enum with
   A = -3 therefore answers None for 253 rather than matching A after a
   narrowing cast.  The switch carries every discriminant the enum declares,
   so a sparse enum needs no range-plus-density assumption (Q127, Q200). */

/* The C initialiser value of a variant's discriminant in its enum type.  A
   `: T` enum is a typedef of T', so the literal cast to T' (enum_c.h); a
   bare C enum takes the int literal cast to the enum tag. */
static const char *from_int_enum_value(Cw *w, const Type *under,
                                       const char *etag, uint64_t bits) {
    Sb b = { 0 };
    const char *lit;
    bool neg;
    uint64_t mag;

    if (under != NULL) {
        lit = enum_disc_lit(w, under, bits);
        return lit;
    }
    neg = enum_disc_neg(NULL, bits);
    mag = enum_disc_mag(bits, neg);
    lit = cint_lit(w, IK_I32, mag, neg);
    if (lit == NULL)
        return NULL;
    sb_printf(&b, "((%s)%s)", etag, lit);
    {
        const char *s = arena_strndup(cw_arena(w), sb_str(&b),
                                      strlen(sb_str(&b)));

        sb_free(&b);
        return s;
    }
}

/* The tag field's initialiser for an Option variant: the discriminant cast to
   the Option tag type (ex_variant's spelling). */
static const char *from_int_tag_value(Cw *w, const Type *under,
                                      const char *tagty, uint64_t disc) {
    Sb b = { 0 };
    const char *s;

    if (under != NULL)
        return enum_disc_lit(w, under, disc);
    sb_printf(&b, "(%s)%" PRIu64, tagty, disc);
    s = arena_strndup(cw_arena(w), sb_str(&b), strlen(sb_str(&b)));
    sb_free(&b);
    return s;
}

const char *ex_from_int(EmitCx *cx, const HirExpr *e) {
    Cw *w;
    const HirExpr *cal, *base, *arg, *const *args;
    const HirDef *en;
    const TyHost *h;
    const Type *et, *opt, *at_ty, *under, *under_opt;
    const void *decl, *optdecl;
    const char *nm, *etag, *otag, *tagty, *argc, *name, *argtxt;
    const char *some_nm;
    uint64_t some_disc, none_disc, bits;
    uint32_t n = 0, nv, i, some_i = UINT32_MAX, none_i = UINT32_MAX;
    bool arg_signed;
    PrimKind pk;
    Sb b;
    Mangler *m;

    if (!cx || !cx->w || !cx->tctx || !e || lv_expr_kind(e) != HX_CALL)
        return NULL;
    w = cx->w;
    h = host_of(cx);
    if (!h || !h->nvariants || !h->variant_name || !h->variant_nfields)
        return NULL;
    cal = lv_expr_a(e);
    if (!cal || lv_expr_kind(cal) != HX_MEMBER)
        return NULL;
    nm = tyctx_sym_str(cx->tctx, lv_expr_name(cal));
    if (nm == NULL || strcmp(nm, "from_int") != 0)
        return NULL;
    base = lv_expr_a(cal);
    if (!base)
        return NULL;
    en = lv_expr_def(base);
    if (!en || lv_def_kind(en) != DK_ENUM)
        return NULL;
    args = lv_expr_list(e, &n);
    if (n != 1 || args == NULL || args[0] == NULL)
        return NULL;
    arg = args[0];

    et = lv_expr_type(base);
    opt = lv_expr_type(e);
    at_ty = lv_expr_type(arg);
    if (lv_ty_kind(et) != TY_ADT || lv_ty_kind(opt) != TY_ADT)
        return NULL;
    if (lv_ty_kind(at_ty) != TY_PRIM || !ty_is_int(at_ty))
        return NULL;
    pk = lv_ty_prim(at_ty);
    arg_signed = prim_is_signed(pk);
    argc = ctype_of(w, at_ty);
    otag = ctype_of(w, opt);
    etag = ctype_adt_tag(w, et);
    if (argc == NULL || otag == NULL || etag == NULL)
        return NULL;
    decl = lv_ty_adt_decl(et);
    optdecl = lv_ty_adt_decl(opt);
    if (decl == NULL || optdecl == NULL)
        return NULL;

    /* Option's Some/None variant positions and discriminants, read through
       the host the way ex_variant reads them. */
    nv = h->nvariants(h->self, optdecl);
    for (i = 0; i < nv; i++) {
        const char *vn = sym_of(cx, h->variant_name(h->self, optdecl, i));

        if (strcmp(vn, "Some") == 0)
            some_i = i;
        else if (strcmp(vn, "None") == 0)
            none_i = i;
    }
    if (some_i == UINT32_MAX || none_i == UINT32_MAX)
        return NULL;
    some_nm = sym_of(cx, h->variant_name(h->self, optdecl, some_i));
    some_disc = some_i;
    none_disc = none_i;
    if (h->variant_disc != NULL) {
        if (h->variant_disc(h->self, optdecl, some_i, &bits))
            some_disc = bits;
        if (h->variant_disc(h->self, optdecl, none_i, &bits))
            none_disc = bits;
    }
    under_opt = enum_underlying_ty(cx->tctx, h, opt);
    tagty = under_opt ? ctype_of(w, under_opt) : tag_ctype(nv);
    if (tagty == NULL)
        return NULL;

    /* The helper's name: mangled from the enum type and the argument type,
       deduplicated in the helper section like chelp_index's. */
    m = mg_new(cw_arena(w));
    mg_helper(m, "from_int");
    mg_gen_begin(m);
    mg_arg_type(m, etag);
    mg_arg_prim(m, prim_name(pk));
    mg_gen_end(m);
    name = mg_finish(m);
    if (cw_once(w, name)) {
        Sb body = { 0 };
        Sb cases = { 0 };
        const char *some_tag = from_int_tag_value(w, under_opt, tagty,
                                                  some_disc);
        const char *none_tag = from_int_tag_value(w, under_opt, tagty,
                                                  none_disc);
        uint32_t ev = h->nvariants(h->self, decl);
        bool any = false;

        if (some_tag == NULL || none_tag == NULL) {
            sb_free(&body);
            sb_free(&cases);
            return NULL;
        }
        under = enum_underlying_ty(cx->tctx, h, et);
        for (i = 0; i < ev; i++) {
            const char *case_lit, *val;
            bool neg;
            uint64_t mag;

            /* ex_variant's rule: a variant without a recorded discriminant
               takes its declaration position. */
            bits = i;
            if (h->variant_disc != NULL)
                (void)h->variant_disc(h->self, decl, i, &bits);
            neg = enum_disc_neg(under, bits);
            mag = enum_disc_mag(bits, neg);
            if (arg_signed) {
                if (neg) {
                    if (mag > (uint64_t)INT64_MAX + 1)
                        continue;
                } else if (mag > (uint64_t)INT64_MAX) {
                    continue;
                }
                case_lit = cint_lit(w, IK_I64, mag, neg);
            } else {
                if (neg)
                    continue;
                case_lit = cint_lit(w, IK_U64, mag, false);
            }
            val = from_int_enum_value(w, under, etag, bits);
            if (case_lit == NULL || val == NULL) {
                sb_free(&body);
                sb_free(&cases);
                return NULL;
            }
            sb_printf(&cases,
                      "    case %s:\n"
                      "        return ((%s){ .tag = %s, "
                      ".payload = { .%s = %s } });\n",
                      case_lit, otag, some_tag, some_nm, val);
            any = true;
        }
        if (any) {
            sb_printf(&body,
                      "static inline %s %s(%s n)\n"
                      "{\n"
                      "    switch ((%s)(n)) {\n",
                      otag, name, argc, arg_signed ? "int64_t" : "uint64_t");
            sb_puts(&body, sb_str(&cases));
            sb_printf(&body,
                      "    default:\n"
                      "        return ((%s){ .tag = %s });\n"
                      "    }\n"
                      "}\n\n",
                      otag, none_tag);
        } else {
            sb_printf(&body,
                      "static inline %s %s(%s n)\n"
                      "{\n"
                      "    (void)n;\n"
                      "    return ((%s){ .tag = %s });\n"
                      "}\n\n",
                      otag, name, argc, otag, none_tag);
        }
        sb_free(&cases);
        cw_printf(w, CW_HELPERS, "%s", sb_str(&body));
        sb_free(&body);
    }

    argtxt = emit_text(cx, arg);
    if (argtxt == NULL)
        return NULL;
    b = (Sb){ 0 };
    sb_printf(&b, "%s(%s)", name, argtxt);
    return ret_dup(cx, &b);
}
