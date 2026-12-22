#include "lower/chelp.h"

#include "lower/mangle.h"
#include "sema/tcfg.h"

/* A checked index has mathematical-value semantics, so a negative signed
   index must be rejected even when its bit pattern would compare below the
   bound after an unsigned conversion. The negative test runs on the signed
   type itself (well defined); only then is the value converted to uint64_t
   for the length comparison. Unsigned kinds skip the negative test. */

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

const char *chelp_index(Cw *w, IntKind idx) {
    const CInt *c = ci(w, idx);
    const char *pn = ik_name(idx);
    Mangler *m;
    const char *fn;

    if (!c || !pn)
        return NULL;
    m = mg_new(cw_arena(w));
    mg_helper(m, "index");
    mg_gen_begin(m);
    mg_arg_prim(m, pn);
    mg_gen_end(m);
    fn = mg_finish(m);
    if (!cw_once(w, fn))
        return fn;

    cw_include(w, "craft_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline size_t %s(%s i, size_t n, const char *file, unsigned line, unsigned col)\n"
              "{\n",
              fn, c->ctype);
    if (c->is_signed)
        cw_printf(w, CW_HELPERS,
                  "    if (SC_UNLIKELY(i < 0 || (uint64_t)i >= (uint64_t)n)) {\n"
                  "        sc_trap_bounds(file, line, col, sc_val_s((int64_t)i), (uint64_t)n);\n"
                  "        SC_UNREACHABLE();\n"
                  "    }\n"
                  "    return (size_t)i;\n"
                  "}\n\n");
    else
        cw_printf(w, CW_HELPERS,
                  "    if (SC_UNLIKELY((uint64_t)i >= (uint64_t)n)) {\n"
                  "        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)i), (uint64_t)n);\n"
                  "        SC_UNREACHABLE();\n"
                  "    }\n"
                  "    return (size_t)i;\n"
                  "}\n\n");
    return fn;
}

/* Checked vector slice range: one check covers all K lanes of a vector at
   index i. The comparison is written so the addition cannot overflow:
   first i <= n, then n - i >= k. A negative signed index is rejected by its
   mathematical value before the unsigned range test, like chelp_index. */
const char *chelp_vec_index(Cw *w, IntKind idx) {
    const CInt *c = ci(w, idx);
    const char *pn = ik_name(idx);
    Mangler *m;
    const char *fn;

    if (!c || !pn)
        return NULL;
    m = mg_new(cw_arena(w));
    mg_helper(m, "vecindex");
    mg_gen_begin(m);
    mg_arg_prim(m, pn);
    mg_gen_end(m);
    fn = mg_finish(m);
    if (!cw_once(w, fn))
        return fn;

    cw_include(w, "craft_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline size_t %s(%s i, size_t n, size_t k, const char *file, unsigned line, unsigned col)\n"
              "{\n",
              fn, c->ctype);
    if (c->is_signed)
        cw_printf(w, CW_HELPERS,
                  "    if (i < 0)\n"
                  "        sc_trap_bounds(file, line, col, sc_val_s((int64_t)i), (uint64_t)n);\n");
    cw_printf(w, CW_HELPERS,
              "    if ((uint64_t)i > (uint64_t)n || (uint64_t)n - (uint64_t)i < (uint64_t)k)\n"
              "        sc_trap_bounds(file, line, col, %s, (uint64_t)n);\n"
              "    return (size_t)i;\n"
              "}\n\n",
              c->is_signed ? "sc_val_s((int64_t)i)" : "sc_val_u((uint64_t)i)");
    return fn;
}
