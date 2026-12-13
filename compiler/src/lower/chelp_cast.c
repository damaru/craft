#include "lower/chelp.h"

#include "lower/mangle.h"
#include "sema/tcfg.h"

/* Integer conversions of spec/language.md §4.8: the value modulo 2^n of the
   target width, read in the target's signedness.  A plain C cast is exact when
   the target is unsigned (C99 makes such a conversion modular), when both types
   are signed and the target is at least as wide, or when an unsigned source
   fits the signed target.  Everything else is implementation-defined in C99 and
   goes through one helper per (from, to) pair. */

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

/* The unsigned C type of the same width as a signed target kind. */
static IntKind unsigned_kind(IntKind k) {
    switch (k) {
    case IK_I8: return IK_U8;
    case IK_I16: return IK_U16;
    case IK_I32: return IK_U32;
    case IK_I64: return IK_U64;
    case IK_ISIZE: return IK_USIZE;
    /* LH-H2: a *signed* c_char is the same width as c_uchar and is not the
       language `char` (that is IK_CHAR, emitted by emit_char with the Unicode
       check).  Without this arm the unsigned kind is IK_COUNT, emit_narrow
       returns before writing the body and chelp_cast_int still hands back the
       name, so the emitted C called a function that was never defined. */
    case IK_C_CHAR: return IK_C_UCHAR;
    case IK_C_SCHAR: return IK_C_UCHAR;
    case IK_C_SHORT: return IK_C_USHORT;
    case IK_C_INT: return IK_C_UINT;
    case IK_C_LONG: return IK_C_ULONG;
    case IK_C_LLONG: return IK_C_ULLONG;
    case IK_C_SSIZE: return IK_USIZE;
    default: return IK_COUNT;
    }
}

static bool exact(const CInt *f, IntKind fk, const CInt *t, IntKind tk) {
    if (fk == tk)
        return true;
    if (tk == IK_CHAR) {
        /* u8 is a Unicode scalar value by construction; every other kind can
           hold a surrogate or a value above U+10FFFF and must be checked. */
        return fk == IK_U8;
    }
    if (!t->is_signed)
        return true;
    if (fk == IK_CHAR)
        return t->bits > 21;            /* max scalar 0x10FFFF needs 22 signed bits */
    if (f->is_signed)
        return f->bits <= t->bits;
    return f->bits < t->bits;
}

static const char *helper_name(Cw *w, const char *op, IntKind from, IntKind to) {
    const char *fn = ik_name(from), *tn = ik_name(to);
    Mangler *m;
    const char *name;

    if (!fn || !tn)
        return NULL;
    m = mg_new(cw_arena(w));
    mg_helper(m, op);
    mg_gen_begin(m);
    mg_arg_prim(m, fn);
    mg_arg_prim(m, tn);
    mg_gen_end(m);
    name = mg_finish(m);
    return name;
}

static void emit_narrow(Cw *w, IntKind tk, const CInt *t, const CInt *f, const char *name) {
    const CInt *u = ci(w, unsigned_kind(tk));

    if (!u)
        return;
    cw_printf(w, CW_HELPERS,
              "static inline %s %s(%s x, const char *file, unsigned line, unsigned col)\n"
              "{\n"
              "    (void)file; (void)line; (void)col;   /* no trap in this conversion */\n"
              "    %s u = (%s)x;\n\n"
              "    if (u <= (%s)%s)\n"
              "        return (%s)u;\n"
              "    return (%s)(-(int64_t)((uint64_t)((%s)((%s)0 - u)) - 1u) - 1);\n"
              "}\n\n",
              t->ctype, name, f->ctype, u->ctype, u->ctype, u->ctype, t->max_c, t->ctype,
              t->ctype, u->ctype, u->ctype);
}

static void emit_char(Cw *w, const CInt *f, const char *name) {
    const char *ty = ci(w, IK_CHAR)->ctype;

    cw_include(w, "safec_trap.h", true);
    cw_printf(w, CW_HELPERS,
              "static inline %s %s(%s x, const char *file, unsigned line, unsigned col)\n"
              "{\n",
              ty, name, f->ctype);
    if (f->is_signed)
        cw_printf(w, CW_HELPERS,
                  "    if (x < 0 || (uint64_t)x > 0x10FFFFu ||\n"
                  "        ((uint64_t)x >= 0xD800u && (uint64_t)x <= 0xDFFFu))\n");
    else
        cw_printf(w, CW_HELPERS,
                  "    if ((uint64_t)x > 0x10FFFFu ||\n"
                  "        ((uint64_t)x >= 0xD800u && (uint64_t)x <= 0xDFFFu))\n");
    cw_printf(w, CW_HELPERS,
              "        sc_trap(file, line, col, SC_TRAP_INT_CONV);\n"
              "    return (%s)x;\n"
              "}\n\n",
              ty);
}

const char *chelp_cast_int(Cw *w, IntKind from, IntKind to) {
    const CInt *f, *t;
    const char *name;

    if ((unsigned)from >= (unsigned)IK_COUNT || (unsigned)to >= (unsigned)IK_COUNT)
        return NULL;
    f = ci(w, from);
    t = ci(w, to);
    if (!f || !t || exact(f, from, t, to))
        return NULL;
    name = helper_name(w, "cast", from, to);
    if (!name)
        return NULL;
    if (!cw_once(w, name))
        return name;
    if (to == IK_CHAR)
        emit_char(w, f, name);
    else
        emit_narrow(w, to, t, f, name);
    return name;
}
