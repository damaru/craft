#include "lower/emit_int.h"

#include <stdio.h>
#include <string.h>

#include "lower/cconst.h"
#include "sir/intrin.h"

/* std/num intrinsic emitters (spec/lib/num.md 6.2, 6.4, 9): the generic
   entry points are bodiless declarations in std/num.craft and are narrowed here
   to the concrete destination type T (an integer primitive). */

static void nfail(Emit *e) {
    if (e)
        e->failed = true;
}

static const Type *num_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    (void)e;
    if (c && lv_call_ntargs(c) > 0)
        t = ty_prune(lv_call_targ(c, 0));
    return t;
}

static const char *num_cty(Emit *e, const Type *t) {
    return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL;
}

static void emit_lit_trap(Emit *e, const SirCall *c, const char *msg) {
    Pos p = lv_origin_pos(lv_term_origin(c));
    const char *file = NULL;
    unsigned line = 1, col = 1;

    cw_include(e->cw, "craft_trap.h", false);
    cw_pos_loc(e->cw, p, &file, &line, &col);
    if (!file)
        file = "";
    em_printf(e, "sc_trap_explicit(%s, %uu, %uu, (const uint8_t *)\"%s\", (size_t)%uu);",
              cstr_bytes(e->cw, (const uint8_t *)file, strlen(file)), line, col,
              msg, (unsigned)strlen(msg));
}

static void num_parse_helper(Emit *e) {
    if (!cw_once(e->cw, "helper:num_parse"))
        return;
    cw_printf(e->cw, CW_HELPERS,
        "static int sc_num_parse_mag(const uint8_t *p, size_t n, uint32_t radix,\n"
        "                            int is_signed, int bits, uint64_t *out,\n"
        "                            int *kind, size_t *at)\n"
        "{\n"
        "    size_t i = 0;\n"
        "    int neg = 0;\n"
        "    uint64_t limit, acc = 0;\n"
        "    if (n == 0) { *kind = 0; *at = n; return 0; }\n"
        "    if (p[0] == '+' || (p[0] == '-' && is_signed)) {\n"
        "        neg = (p[0] == '-');\n"
        "        i = 1;\n"
        "        if (i == n) { *kind = 0; *at = n; return 0; }\n"
        "    } else if (p[0] == '-') {\n"
        "        *kind = 1; *at = 0; return 0;\n"
        "    }\n"
        "    if (is_signed) {\n"
        "        uint64_t half = (uint64_t)1 << (bits - 1);\n"
        "        limit = neg ? half : half - 1;\n"
        "    } else {\n"
        "        limit = (bits == 64) ? ~(uint64_t)0 : (((uint64_t)1 << bits) - 1);\n"
        "    }\n"
        "    while (i < n) {\n"
        "        uint8_t c = p[i];\n"
        "        int d;\n"
        "        if (c >= '0' && c <= '9') d = c - '0';\n"
        "        else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;\n"
        "        else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;\n"
        "        else d = -1;\n"
        "        if (d < 0 || (uint32_t)d >= radix) { *kind = 1; *at = i; return 0; }\n"
        "        {\n"
        "            uint64_t q = limit / (uint64_t)radix;\n"
        "            uint64_t r = limit %% (uint64_t)radix;\n"
        "            if (acc > q || (acc == q && (uint64_t)d > r)) {\n"
        "                *kind = neg ? 3 : 2; *at = i; return 0;\n"
        "            }\n"
        "        }\n"
        "        acc = acc * (uint64_t)radix + (uint64_t)d;\n"
        "        i++;\n"
        "    }\n"
        "    *out = neg ? (uint64_t)(0 - acc) : acc;\n"
        "    return 1;\n"
        "}\n\n");
}

static void num_f2i_helper(Emit *e) {
    if (!cw_once(e->cw, "helper:num_f2i"))
        return;
    cw_printf(e->cw, CW_HELPERS,
        "static int sc_num_f2i_ok(double x, int is_signed, int bits, uint64_t *out)\n"
        "{\n"
        "    double lo, hi;\n"
        "    if (x != x) return 0;\n"
        "    if (is_signed) {\n"
        "        double h = (double)((uint64_t)1 << (bits - 1));\n"
        "        lo = -h; hi = h;\n"
        "    } else {\n"
        "        lo = 0.0;\n"
        "        hi = (bits == 64) ? 18446744073709551616.0 : (double)((uint64_t)1 << bits);\n"
        "    }\n"
        "    if (x >= hi) return 0;\n"
        "    if (x < lo && !(x > lo - 1.0)) return 0;\n"
        "    if (is_signed) *out = (uint64_t)(int64_t)x; else *out = (uint64_t)x;\n"
        "    return 1;\n"
        "}\n"
        "static uint64_t sc_num_f2i_sat(double x, int is_signed, int bits)\n"
        "{\n"
        "    double lo, hi;\n"
        "    uint64_t lo_bits, hi_bits;\n"
        "    if (x != x) return 0;\n"
        "    if (is_signed) {\n"
        "        uint64_t half = (uint64_t)1 << (bits - 1);\n"
        "        double h = (double)half;\n"
        "        lo = -h; hi = h; lo_bits = half; hi_bits = half - 1;\n"
        "    } else {\n"
        "        lo = 0.0;\n"
        "        hi = (bits == 64) ? 18446744073709551616.0 : (double)((uint64_t)1 << bits);\n"
        "        lo_bits = 0;\n"
        "        hi_bits = (bits == 64) ? ~(uint64_t)0 : (((uint64_t)1 << bits) - 1);\n"
        "    }\n"
        "    if (x >= hi) return hi_bits;\n"
        "    if (x < lo && !(x > lo - 1.0)) return lo_bits;\n"
        "    if (is_signed) return (uint64_t)(int64_t)x;\n"
        "    return (uint64_t)x;\n"
        "}\n\n");
}

static bool parse_common(Emit *e, const SirCall *c, const char *dst,
                         bool with_radix) {
    const Type *t;
    const char *ct, *sex;
    bool sg;
    uint32_t n = e ? e->ntmp++ : 0;
    const SirOperand *a0, *a1 = NULL;

    if (!e || !e->cw || !c || !dst)
        return false;
    t = num_ty(e, c);
    ct = num_cty(e, t);
    if (!ct || !ty_is_int(t) || lv_call_nargs(c) < (with_radix ? 2u : 1u)) {
        nfail(e);
        return false;
    }
    a0 = lv_call_arg(c, 0);
    if (with_radix)
        a1 = lv_call_arg(c, 1);
    sex = emitx_operand(e, a0);
    if (!sex) {
        nfail(e);
        return false;
    }
    sg = ty_is_signed(t);
    /* sc_str is defined in the generated C aggregate header section. */
    num_parse_helper(e);
    em_printf(e, "{");
    em_printf(e, "sc_str sc_s%u = %s;", n, sex);
    if (with_radix) {
        const char *rex = emitx_operand(e, a1);
        if (!rex) {
            nfail(e);
            return false;
        }
        em_printf(e, "uint32_t sc_r%u = (uint32_t)(%s);", n, rex);
        em_printf(e, "if (sc_r%u < 2u || sc_r%u > 36u) {", n, n);
        emit_lit_trap(e, c, "num.parse_int_radix: radix must be in 2..=36");
        em_printf(e, "}");
    }
    em_printf(e, "int sc_k%u = 0; size_t sc_at%u = 0; uint64_t sc_m%u = 0;", n, n, n);
    if (with_radix)
        em_printf(e, "if (sc_num_parse_mag(sc_s%u.ptr, sc_s%u.len, sc_r%u, %d, (int)(sizeof(%s) * 8u), &sc_m%u, &sc_k%u, &sc_at%u)) {",
                  n, n, n, sg ? 1 : 0, ct, n, n, n);
    else
        em_printf(e, "if (sc_num_parse_mag(sc_s%u.ptr, sc_s%u.len, 10u, %d, (int)(sizeof(%s) * 8u), &sc_m%u, &sc_k%u, &sc_at%u)) {",
                  n, n, sg ? 1 : 0, ct, n, n, n);
    em_printf(e, "%s.tag = (uint8_t)0; %s.payload.Ok = (%s)sc_m%u;",
              dst, dst, ct, n);
    em_printf(e, "} else { %s.tag = (uint8_t)1; %s.payload.Err.kind = sc_k%u; "
                 "%s.payload.Err.at = sc_at%u; }", dst, dst, n, dst, n);
    em_printf(e, "}");
    return true;
}

void intrin_num_parse_int(Emit *e, const SirCall *c, const char *dst) {
    if (!parse_common(e, c, dst, false))
        nfail(e);
}

void intrin_num_parse_int_radix(Emit *e, const SirCall *c, const char *dst) {
    if (!parse_common(e, c, dst, true))
        nfail(e);
}

void intrin_num_try_f2i(Emit *e, const SirCall *c, const char *dst) {
    const Type *t;
    const char *ct, *x;
    uint32_t n;
    bool sg;

    if (!e || !e->cw || !c || !dst) {
        nfail(e);
        return;
    }
    t = num_ty(e, c);
    ct = num_cty(e, t);
    if (!ct || !ty_is_int(t) || lv_call_nargs(c) < 1) {
        nfail(e);
        return;
    }
    x = emitx_operand(e, lv_call_arg(c, 0));
    if (!x) {
        nfail(e);
        return;
    }
    sg = ty_is_signed(t);
    n = e->ntmp++;
    num_f2i_helper(e);
    em_printf(e, "{ uint64_t sc_m%u = 0;", n);
    em_printf(e, "if (sc_num_f2i_ok((double)(%s), %d, (int)(sizeof(%s) * 8u), &sc_m%u)) {",
              x, sg ? 1 : 0, ct, n);
    em_printf(e, "%s.tag = (uint8_t)1; %s.payload.Some = (%s)sc_m%u; }",
              dst, dst, ct, n);
    em_printf(e, "else { %s.tag = (uint8_t)0; } }", dst);
}

void intrin_num_sat_f2i(Emit *e, const SirCall *c, const char *dst) {
    const Type *t;
    const char *ct, *x;
    bool sg;

    if (!e || !e->cw || !c || !dst) {
        nfail(e);
        return;
    }
    t = num_ty(e, c);
    ct = num_cty(e, t);
    if (!ct || !ty_is_int(t) || lv_call_nargs(c) < 1) {
        nfail(e);
        return;
    }
    x = emitx_operand(e, lv_call_arg(c, 0));
    if (!x) {
        nfail(e);
        return;
    }
    sg = ty_is_signed(t);
    num_f2i_helper(e);
    em_printf(e, "%s = (%s)sc_num_f2i_sat((double)(%s), %d, (int)(sizeof(%s) * 8u));",
              dst, ct, x, sg ? 1 : 0, ct);
}
