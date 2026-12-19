#include "lower/chelp.h"

#include "lower/mangle.h"
#include "sema/tcfg.h"

static const CInt *ci(Cw *w, IntKind k) {
    const LayoutModel *m = cw_model(w);

    if (!m) {
        static LayoutModel host;
        static bool live;

        if (!live) {
            TargetCfg cfg;

            tcfg_host(&cfg);
            layout_model_from(&cfg, &host);
            live = true;
        }
        m = &host;
    }
    return cint_get(m, k);
}

static const char *ik_name(IntKind k) {
    switch (k) {
    case IK_I8: return "i8";
    case IK_I16: return "i16";
    case IK_I32: return "i32";
    case IK_I64: return "i64";
    case IK_U8: return "u8";
    case IK_U16: return "u16";
    case IK_U32: return "u32";
    case IK_U64: return "u64";
    case IK_USIZE: return "usize";
    case IK_ISIZE: return "isize";
    case IK_CHAR: return "char";
    case IK_C_CHAR: return "c_char";
    case IK_C_SCHAR: return "c_schar";
    case IK_C_UCHAR: return "c_uchar";
    case IK_C_SHORT: return "c_short";
    case IK_C_USHORT: return "c_ushort";
    case IK_C_INT: return "c_int";
    case IK_C_UINT: return "c_uint";
    case IK_C_LONG: return "c_long";
    case IK_C_ULONG: return "c_ulong";
    case IK_C_LLONG: return "c_longlong";
    case IK_C_ULLONG: return "c_ulonglong";
    case IK_C_SSIZE: return "c_ssize";
    default: return NULL;
    }
}

static const char *helper_name(Cw *w, const char *op, IntKind val, IntKind cnt) {
    const char *vn = ik_name(val), *cn = ik_name(cnt);
    Mangler *m;
    const char *fn;

    if (!vn || !cn)
        return NULL;
    m = mg_new(cw_arena(w));
    mg_helper(m, op);
    mg_gen_begin(m);
    mg_arg_prim(m, vn);
    mg_arg_prim(m, cn);
    mg_gen_end(m);
    fn = mg_finish(m);
    return fn;
}

const char *chelp_shift(Cw *w, IntKind val, IntKind cnt, bool left) {
    const CInt *cv = ci(w, val), *cc = ci(w, cnt);
    const char *fn;

    if (!cv || !cc)
        return NULL;
    fn = helper_name(w, left ? "shl" : "shr", val, cnt);
    if (!fn)
        return NULL;
    if (!cw_once(w, fn))
        return fn;

    cw_include(w, "safec_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline %s %s(%s v, %s n, const char *file, unsigned line, unsigned col)\n{\n",
              cv->ctype, fn, cv->ctype, cc->ctype);
    if (cc->is_signed)
        cw_printf(w, CW_HELPERS, "    if (n < 0 || (uint64_t)n >= %uu)\n", (unsigned)cv->bits);
    else
        cw_printf(w, CW_HELPERS, "    if ((uint64_t)n >= %uu)\n", (unsigned)cv->bits);
    cw_printf(w, CW_HELPERS, "        sc_trap(file, line, col, SC_TRAP_SHIFT);\n");
    if (left)
        cw_printf(w, CW_HELPERS, "    return (%s)((%s)(v) << n);\n", cv->ctype, cv->wide);
    else if (!cv->is_signed)
        cw_printf(w, CW_HELPERS, "    return (%s)((%s)(v) >> n);\n", cv->ctype, cv->wide);
    else {
        cw_printf(w, CW_HELPERS, "    if (v < 0)\n");
        cw_printf(w, CW_HELPERS, "        return (%s)(~((~(%s)(v)) >> n));\n", cv->ctype, cv->wide);
        cw_printf(w, CW_HELPERS, "    return (%s)((%s)(v) >> n);\n", cv->ctype, cv->wide);
    }
    cw_printf(w, CW_HELPERS, "}\n\n");
    return fn;
}
