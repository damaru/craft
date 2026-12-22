#include "lower/chelp.h"
#include "lower/mangle.h"

/* Division and remainder never use the C signed operator on values that may
   overflow: the operation runs on the unsigned equivalent, the sign is restored
   afterwards, and MIN / -1 overflowing is trapped before it can be computed.
   Signedness is decided by the generated C compiler through `sgn`, so a plain
   `char` follows the target ABI without a LayoutModel here. */

typedef struct {
    const char *c;      /* C spelling of the result type */
    const char *u;      /* C spelling of its unsigned equivalent */
    const char *prim;   /* Craft primitive name for the mangled component */
} DivTy;

static const DivTy types[IK_COUNT] = {
    [IK_I8] = { "int8_t", "uint8_t", "i8" },
    [IK_I16] = { "int16_t", "uint16_t", "i16" },
    [IK_I32] = { "int32_t", "uint32_t", "i32" },
    [IK_I64] = { "int64_t", "uint64_t", "i64" },
    [IK_U8] = { "uint8_t", "uint8_t", "u8" },
    [IK_U16] = { "uint16_t", "uint16_t", "u16" },
    [IK_U32] = { "uint32_t", "uint32_t", "u32" },
    [IK_U64] = { "uint64_t", "uint64_t", "u64" },
    [IK_USIZE] = { "size_t", "size_t", "usize" },
    [IK_ISIZE] = { "ptrdiff_t", "size_t", "isize" },
    [IK_CHAR] = { "uint32_t", "uint32_t", "char" },
    [IK_C_CHAR] = { "char", "unsigned char", "c_char" },
    [IK_C_SCHAR] = { "signed char", "unsigned char", "c_schar" },
    [IK_C_UCHAR] = { "unsigned char", "unsigned char", "c_uchar" },
    [IK_C_SHORT] = { "short", "unsigned short", "c_short" },
    [IK_C_USHORT] = { "unsigned short", "unsigned short", "c_ushort" },
    [IK_C_INT] = { "int", "unsigned int", "c_int" },
    [IK_C_UINT] = { "unsigned int", "unsigned int", "c_uint" },
    [IK_C_LONG] = { "long", "unsigned long", "c_long" },
    [IK_C_ULONG] = { "unsigned long", "unsigned long", "c_ulong" },
    [IK_C_LLONG] = { "long long", "unsigned long long", "c_longlong" },
    [IK_C_ULLONG] = { "unsigned long long", "unsigned long long", "c_ulonglong" },
    [IK_C_SSIZE] = { "ssize_t", "size_t", "c_ssize" },
};

static Arena *name_arena;
static Mangler *name_mg;

static const char *helper_name(const DivTy *t, bool rem) {
    if (name_arena == NULL) {
        name_arena = arena_new();
        name_mg = mg_new(name_arena);
    }
    mg_reset(name_mg);
    mg_helper(name_mg, rem ? "rem" : "div");
    mg_gen_begin(name_mg);
    mg_arg_prim(name_mg, t->prim);
    mg_gen_end(name_mg);
    return mg_finish(name_mg);
}

static void emit(Cw *w, const DivTy *t, const char *name, bool rem) {
    const char *op = rem ? "%" : "/";
    const char *cond = rem ? "aneg" : "aneg != bneg";
    const char *zero = rem ? "SC_TRAP_REM_ZERO" : "SC_TRAP_DIV_ZERO";
    const char *ovf = rem ? "SC_TRAP_REM_OVERFLOW" : "SC_TRAP_DIV_OVERFLOW";
    const char *ztext = rem ? "remainder by zero" : "division by zero";
    const char *otext = rem ? "remainder overflow (MIN % -1)" : "division overflow (MIN / -1)";
    char sgn[64], sh[64], va[128], vb[128];

    snprintf(sgn, sizeof sgn, "((%s)-1 < (%s)1)", t->c, t->c);
    snprintf(sh, sizeof sh, "(sizeof(%s) * 8u - 1u)", t->c);
    snprintf(va, sizeof va, "%s ? sc_val_s((int64_t)a) : sc_val_u((uint64_t)a)", sgn);
    snprintf(vb, sizeof vb, "%s ? sc_val_s((int64_t)b) : sc_val_u((uint64_t)b)", sgn);

    cw_include(w, "craft_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline %s %s(%s a, %s b, const char *file, unsigned line, unsigned col)\n"
              "{\n"
              "    %s ua, ub, uq;\n"
              "    int aneg, bneg;\n"
              "    const int sgn = %s;\n\n",
              t->c, name, t->c, t->c, t->u, sgn);
    cw_printf(w, CW_HELPERS,
              "    if (b == 0)\n"
              "        sc_trap_op(file, line, col, %s, \"%s\", 2, %s, %s);\n",
              zero, ztext, va, vb);
    cw_printf(w, CW_HELPERS,
              "    if (sgn && b == (%s)-1 && (%s)a == (%s)((%s)1 << %s))\n"
              "        sc_trap_op(file, line, col, %s, \"%s\", 2, %s, %s);\n\n",
              t->c, t->u, t->u, t->u, sh, ovf, otext, va, vb);
    cw_printf(w, CW_HELPERS,
              "    ua = (%s)a;\n"
              "    ub = (%s)b;\n"
              "    if (!sgn)\n"
              "        return (%s)(ua %s ub);\n"
              "    aneg = (int)((ua >> %s) & 1u);\n"
              "    bneg = (int)((ub >> %s) & 1u);\n"
              "    if (aneg)\n"
              "        ua = (%s)(0u - ua);\n"
              "    if (bneg)\n"
              "        ub = (%s)(0u - ub);\n",
              t->u, t->u, t->c, op, sh, sh, t->u, t->u);
    cw_printf(w, CW_HELPERS,
              "    uq = (%s)(ua %s ub);\n"
              "    if (%s)\n"
              "        uq = (%s)(0u - uq);\n"
              "    return (%s)uq;\n"
              "}\n\n",
              t->u, op, cond, t->u, t->c);
}

const char *chelp_div(Cw *w, IntKind k, bool rem) {
    const DivTy *t;
    const char *name;
    char key[48];

    if ((unsigned)k >= (unsigned)IK_COUNT)
        return NULL;
    t = &types[k];
    name = helper_name(t, rem);
    snprintf(key, sizeof key, "%s:%d", rem ? "rem" : "div", (int)k);
    if (cw_once(w, key))
        emit(w, t, name, rem);
    return name;
}
