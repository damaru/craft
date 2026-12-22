#include "lower/chelp.h"
#include "lower/mangle.h"

#include <inttypes.h>
#include <stdio.h>

#include "sema/tcfg.h"
/* Float to integer (spec 4.8, Q34): truncate toward zero, trap on NaN or on a
   value whose truncation is outside the target range.  The bounds are
   exclusive doubles, so the bound itself is representable and a value equal to
   it is caught; for a 64-bit signed target the lower bound is inclusive because
   MIN - 1 is not representable as a double.  `from_f32` only selects the
   parameter type: every comparison runs in double, where a float value is
   exact. */

static const char *const prim[IK_COUNT] = {
    [IK_I8] = "i8", [IK_I16] = "i16", [IK_I32] = "i32", [IK_I64] = "i64",
    [IK_U8] = "u8", [IK_U16] = "u16", [IK_U32] = "u32", [IK_U64] = "u64",
    [IK_USIZE] = "usize", [IK_ISIZE] = "isize", [IK_CHAR] = "char",
    [IK_C_CHAR] = "c_char", [IK_C_SCHAR] = "c_schar", [IK_C_UCHAR] = "c_uchar",
    [IK_C_SHORT] = "c_short", [IK_C_USHORT] = "c_ushort", [IK_C_INT] = "c_int",
    [IK_C_UINT] = "c_uint", [IK_C_LONG] = "c_long", [IK_C_ULONG] = "c_ulong",
    [IK_C_LLONG] = "c_longlong", [IK_C_ULLONG] = "c_ulonglong",
    [IK_C_SSIZE] = "c_ssize",
};

static const CInt *ci_of(Cw *w, IntKind k) {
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

static Arena *name_arena;
static Mangler *name_mg;

static const char *helper_name(const char *to, bool from_f32) {
    if (name_arena == NULL) {
        name_arena = arena_new();
        name_mg = mg_new(name_arena);
    }
    mg_reset(name_mg);
    mg_helper(name_mg, "f2i");
    mg_gen_begin(name_mg);
    mg_arg_prim(name_mg, to);
    mg_arg_prim(name_mg, from_f32 ? "f32" : "f64");
    mg_gen_end(name_mg);
    return mg_finish(name_mg);
}

static void bounds(const CInt *ci, char *lo, size_t lon, char *hi, size_t hin) {
    int bits = ci->bits;

    if (ci->is_signed) {
        if (bits >= 64) {
            snprintf(lo, lon, "v >= -9223372036854775808.0");
            snprintf(hi, hin, "v < 9223372036854775808.0");
        } else {
            uint64_t minmag = (UINT64_C(1) << (bits - 1)) + 1;
            uint64_t maxmag = UINT64_C(1) << (bits - 1);

            snprintf(lo, lon, "v > -%" PRIu64 ".0", minmag);
            snprintf(hi, hin, "v < %" PRIu64 ".0", maxmag);
        }
    } else {
        snprintf(lo, lon, "v > -1.0");
        if (bits >= 64)
            snprintf(hi, hin, "v < 18446744073709551616.0");
        else
            snprintf(hi, hin, "v < %" PRIu64 ".0", UINT64_C(1) << bits);
    }
}

static void emit(Cw *w, const CInt *ci, const char *name, bool from_f32) {
    char lo[64], hi[64];

    bounds(ci, lo, sizeof lo, hi, sizeof hi);
    cw_include(w, "craft_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline %s %s(%s v, const char *file, unsigned line, unsigned col)\n"
              "{\n"
              "    if (!(%s && %s))\n"
              "        sc_trap_op(file, line, col, SC_TRAP_FLOAT_CONV,\n"
              "                   \"float to integer conversion out of range or NaN\",\n"
              "                   0, sc_val_u(0u), sc_val_u(0u));\n"
              "    return (%s)v;\n"
              "}\n\n",
              ci->ctype, name, from_f32 ? "float" : "double", lo, hi, ci->ctype);
}

const char *chelp_f2i(Cw *w, IntKind to, bool from_f32) {
    const CInt *ci;
    const char *name;
    char key[48];

    if ((unsigned)to >= (unsigned)IK_COUNT || prim[to] == NULL)
        return NULL;
    ci = ci_of(w, to);
    if (!ci || ci->bits <= 0)
        return NULL;
    name = helper_name(prim[to], from_f32);
    snprintf(key, sizeof key, "f2i:%d:%d", (int)to, from_f32 ? 1 : 0);
    if (cw_once(w, key))
        emit(w, ci, name, from_f32);
    return name;
}
