#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/cwriter.h"
#include "lower/layout.h"
#include "sema/tcfg.h"
#include "base/arena.h"
#include "cctest.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* The helper bodies name sc_trap* from <craft_trap.h>.  That header is not
   part of this milestone, so the test writes a recording stand-in that keeps
   the kind (and the bounds operands) and unwinds through longjmp.  The
   generated program then checks the value or the trap kind at every site. */

static char incdir[CCT_PATH_MAX];
static char incflag[CCT_PATH_MAX + 4];

static const char trap_hdr[] =
    "#ifndef SC_TU_CRAFT_TRAP_H\n"
    "#define SC_TU_CRAFT_TRAP_H\n"
    "#include <stdint.h>\n"
    "#include <stddef.h>\n"
    "#include <setjmp.h>\n"
    "#if defined(__GNUC__) || defined(__clang__)\n"
    "#define SC_UNLIKELY(x) __builtin_expect(!!(x), 0)\n"
    "#define SC_UNREACHABLE() __builtin_unreachable()\n"
    "#else\n"
    "#define SC_UNLIKELY(x) (x)\n"
    "#define SC_UNREACHABLE() ((void)0)\n"
    "#endif\n"
    "typedef enum { SC_TRAP_DIV_ZERO = 1, SC_TRAP_DIV_OVERFLOW, SC_TRAP_REM_ZERO,\n"
    "               SC_TRAP_REM_OVERFLOW, SC_TRAP_SHIFT, SC_TRAP_FLOAT_CONV,\n"
    "               SC_TRAP_INT_CONV, SC_TRAP_REQUIRES, SC_TRAP_KEY_ABSENT,\n"
    "               SC_TRAP_DROP, SC_TRAP_ALLOC, SC_TRAP_UNREACHABLE,\n"
    "               SC_TRAP_OVERFLOW, SC_TRAP_BOUNDS } sc_trap_kind;\n"
    "typedef struct { uint64_t mag; int neg; } sc_val;\n"
    "static inline sc_val sc_val_u(uint64_t v) { sc_val r; r.mag = v; r.neg = 0; return r; }\n"
    "static inline sc_val sc_val_s(int64_t v) { sc_val r; r.neg = v < 0; r.mag = r.neg ? 0 - (uint64_t)v : (uint64_t)v; return r; }\n"
    "static jmp_buf sc_jb;\n"
    "static volatile int sc_hit;\n"
    "static volatile uint64_t sc_bmag;\n"
    "static volatile int sc_bneg;\n"
    "static volatile uint64_t sc_ilen;\n"
    "static inline void sc_trap(const char *file, unsigned line, unsigned col, int kind)\n"
    "{\n"
    "    (void)file; (void)line; (void)col;\n"
    "    sc_hit = kind;\n"
    "    longjmp(sc_jb, 1);\n"
    "}\n"
    "static inline void sc_trap_bounds(const char *file, unsigned line, unsigned col,\n"
    "                                  sc_val idx, uint64_t len)\n"
    "{\n"
    "    (void)file; (void)line; (void)col;\n"
    "    sc_bmag = idx.mag; sc_bneg = idx.neg; sc_ilen = len;\n"
    "    sc_hit = SC_TRAP_BOUNDS;\n"
    "    longjmp(sc_jb, 1);\n"
    "}\n"
    "static inline void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,\n"
    "                              const char *what, int nvals, sc_val a, sc_val b)\n"
    "{\n"
    "    (void)file; (void)line; (void)col; (void)what; (void)nvals;\n"
    "    (void)a; (void)b;\n"
    "    sc_hit = kind;\n"
    "    longjmp(sc_jb, 1);\n"
    "}\n"
    "#endif\n";

static const char prelude_c[] =
    "static int sc_err;\n"
    "#define TU_FAIL() do { sc_err = __LINE__; goto done; } while (0)\n"
    "#define TU_CALL(e, w) do { sc_hit = 0; if (setjmp(sc_jb) != 0) { TU_FAIL(); } \\\n"
    "    else if ((long long)(e) != (long long)(w)) { TU_FAIL(); } } while (0)\n"
    "#define TU_CALLU(e, w) do { sc_hit = 0; if (setjmp(sc_jb) != 0) { TU_FAIL(); } \\\n"
    "    else if ((unsigned long long)(e) != (unsigned long long)(w)) { TU_FAIL(); } } while (0)\n"
    "#define TU_TRAP(k, e) do { sc_hit = 0; if (setjmp(sc_jb) == 0) { (void)(e); TU_FAIL(); } \\\n"
    "    else if (sc_hit != (k)) { TU_FAIL(); } } while (0)\n"
    "#define TU_NAN (__builtin_nan(\"\"))\n"
    "#define TU_INF (__builtin_inf())\n"
    "#define TU_NANF (__builtin_nanf(\"\"))\n"
    "#define TU_INFF (__builtin_inff())\n";

static Cw *mk_w(Arena **ap, LayoutModel *m) {
    TargetCfg t;
    Cw *w;

    *ap = arena_new();
    tcfg_host(&t);
    layout_model_from(&t, m);
    w = cw_new(*ap, NULL, "chelp_conv.c", false);
    cw_set_model(w, m);
    return w;
}

static void add(CctBuf *b, const char *fmt, ...) {
    char tmp[8192];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    cct_puts(b, tmp);
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static void write_trap_hdr(void) {
    char path[CCT_PATH_MAX + 16];
    FILE *f;

    mkdir(incdir, 0700);
    snprintf(path, sizeof path, "%s/craft_trap.h", incdir);
    f = fopen(path, "w");
    if (!f) {
        CHECK(0);
        return;
    }
    fputs(trap_hdr, f);
    fclose(f);
}

static int run_c(const char *src, const char *what) {
    Cct t;
    const char *flags[4];
    int rc;

    flags[0] = "-std=c11";
    flags[1] = "-pedantic";
    flags[2] = "-Werror";
    flags[3] = incflag;
    if (!cct_init(&t)) {
        CHECK(0);
        return 1;
    }
    rc = cct_compile(&t, src, flags, 4);
    if (rc != 0) {
        fprintf(stderr, "%s: compile failed:\n%s\n", what, t.err_text);
        cct_free(&t);
        return 1;
    }
    rc = cct_run(&t);
    if (rc != 0) {
        if (getenv("SC_DUMP_SRC"))
            fprintf(stderr, "---- generated source ----\n%s\n", src);
        fprintf(stderr, "%s: run failed (%d):\n%s%s\n", what, rc, t.err_text, t.out_text);
        cct_free(&t);
        return 1;
    }
    cct_free(&t);
    return 0;
}

static void test_shift(void) {
    Arena *a;
    LayoutModel m;
    Cw *w = mk_w(&a, &m);
    const char *sl, *sr, *ul, *ur, *ssl, *ssr;
    char *src;
    CctBuf b = { 0 };

    sl = chelp_shift(w, IK_I8, IK_U8, true);
    sr = chelp_shift(w, IK_I8, IK_U8, false);
    ul = chelp_shift(w, IK_U8, IK_U8, true);
    ur = chelp_shift(w, IK_U8, IK_U8, false);
    ssl = chelp_shift(w, IK_I8, IK_I8, true);
    ssr = chelp_shift(w, IK_I8, IK_I8, false);
    {
        const char *s16l = chelp_shift(w, IK_I16, IK_U16, true);
        const char *s16r = chelp_shift(w, IK_I16, IK_U16, false);
        const char *u16l = chelp_shift(w, IK_U16, IK_U16, true);
        const char *s32l = chelp_shift(w, IK_I32, IK_U32, true);
        const char *s32r = chelp_shift(w, IK_I32, IK_U32, false);
        const char *u32r = chelp_shift(w, IK_U32, IK_U32, false);
        const char *s64l = chelp_shift(w, IK_I64, IK_U64, true);
        const char *s64r = chelp_shift(w, IK_I64, IK_U64, false);
        const char *u64l = chelp_shift(w, IK_U64, IK_U64, true);
        const char *u64r = chelp_shift(w, IK_U64, IK_U64, false);
        CHECK(s16l && s16r && u16l && s32l && s32r && u32r && s64l && s64r && u64l && u64r);
        if (!(sl && sr && ul && ur && ssl && ssr
              && s16l && s16r && u16l && s32l && s32r && u32r
              && s64l && s64r && u64l && u64r)) {
            arena_free(a);
            return;
        }
        src = render(w);

        cct_puts(&b, "#include <craft_trap.h>\n");
        cct_puts(&b, src);
        cct_puts(&b, prelude_c);
        cct_puts(&b, "int main(void)\n{\n");
        add(&b,
            "    TU_CALL(%s((int16_t)-1, (uint16_t)15, \"t\", 1u, 1u), (int16_t)INT16_MIN);\n"
            "    TU_CALL(%s((int16_t)-16, (uint16_t)2, \"t\", 1u, 1u), (int16_t)-4);\n"
            "    TU_TRAP(SC_TRAP_SHIFT, %s((uint16_t)1, (uint16_t)16, \"t\", 1u, 1u));\n"
            "    TU_CALL(%s((int32_t)1, (uint32_t)31, \"t\", 1u, 1u), INT32_MIN);\n"
            "    TU_CALL(%s((int32_t)-8, (uint32_t)2, \"t\", 1u, 1u), (int32_t)-2);\n"
            "    TU_TRAP(SC_TRAP_SHIFT, %s((uint32_t)1, (uint32_t)32, \"t\", 1u, 1u));\n"
            "    TU_CALL(%s((int64_t)1, (uint64_t)63, \"t\", 1u, 1u), INT64_MIN);\n"
            "    TU_CALL(%s((int64_t)-64, (uint64_t)3, \"t\", 1u, 1u), (int64_t)-8);\n"
            "    TU_CALL(%s((uint64_t)1, (uint64_t)63, \"t\", 1u, 1u), UINT64_C(1) << 63);\n"
            "    TU_TRAP(SC_TRAP_SHIFT, %s((uint64_t)1, (uint64_t)64, \"t\", 1u, 1u));\n",
            s16l, s16r, u16l, s32l, s32r, u32r, s64l, s64r, u64l, u64r);
    }
    add(&b, "    { volatile int v, n;\n"
            "      for (v = -128; v <= 127; v++)\n"
            "        for (n = 0; n < 8; n++) {\n"
            "          TU_CALL(%s((int8_t)v, (uint8_t)n, \"t\", 1u, 1u), (int8_t)((uint32_t)v << n));\n"
            "          TU_CALL(%s((int8_t)v, (uint8_t)n, \"t\", 1u, 1u),\n"
            "                  v < 0 ? (int8_t)(~((~(uint32_t)v) >> n)) : (int8_t)((uint32_t)v >> n));\n"
            "          TU_CALL(%s((int8_t)v, (int8_t)n, \"t\", 1u, 1u), (int8_t)((uint32_t)v << n));\n"
            "          TU_CALL(%s((int8_t)v, (int8_t)n, \"t\", 1u, 1u),\n"
            "                  v < 0 ? (int8_t)(~((~(uint32_t)v) >> n)) : (int8_t)((uint32_t)v >> n));\n"
            "        } }\n", sl, sr, ssl, ssr);
    add(&b, "    { volatile int v, n;\n"
            "      for (v = 0; v <= 255; v++)\n"
            "        for (n = 0; n < 8; n++) {\n"
            "          TU_CALL(%s((uint8_t)v, (uint8_t)n, \"t\", 1u, 1u), (uint8_t)((uint32_t)v << n));\n"
            "          TU_CALL(%s((uint8_t)v, (uint8_t)n, \"t\", 1u, 1u), (uint8_t)((uint32_t)v >> n));\n"
            "        } }\n", ul, ur);
    add(&b,
        "    TU_TRAP(SC_TRAP_SHIFT, %s((int8_t)0, (uint8_t)8, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_SHIFT, %s((int8_t)0, (uint8_t)255, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_SHIFT, %s((uint8_t)0, (uint8_t)8, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_SHIFT, %s((int8_t)0, (int8_t)-1, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_SHIFT, %s((int8_t)0, (int8_t)8, \"t\", 1u, 1u));\n"
        "    TU_CALL(%s((int8_t)1, (int8_t)7, \"t\", 1u, 1u), (int8_t)((uint32_t)1 << 7));\n",
        sl, sl, ul, ssl, ssl, ssl);
    cct_puts(&b, "done:\n    return sc_err;\n}\n");

    CHECK(run_c(b.p, "shift") == 0);
    free(src);
    cct_buf_free(&b);
    arena_free(a);
}

static void test_cast(void) {
    Arena *a;
    LayoutModel m;
    Cw *w = mk_w(&a, &m);
    const char *i16i8, *u8i8, *u16i8, *chari8, *i32char, *u32char;
    const char *i32cchar, *u32cchar;
    char *src;
    CctBuf b = { 0 };

    /* exact conversions must stay plain C casts with no helper */
    CHECK(chelp_cast_int(w, IK_U8, IK_CHAR) == NULL);
    CHECK(chelp_cast_int(w, IK_I8, IK_U8) == NULL);
    CHECK(chelp_cast_int(w, IK_I8, IK_I16) == NULL);
    CHECK(chelp_cast_int(w, IK_U8, IK_I16) == NULL);
    CHECK(chelp_cast_int(w, IK_CHAR, IK_I32) == NULL);

    i16i8 = chelp_cast_int(w, IK_I16, IK_I8);
    u8i8 = chelp_cast_int(w, IK_U8, IK_I8);
    u16i8 = chelp_cast_int(w, IK_U16, IK_I8);
    chari8 = chelp_cast_int(w, IK_CHAR, IK_I8);
    i32char = chelp_cast_int(w, IK_I32, IK_CHAR);
    u32char = chelp_cast_int(w, IK_U32, IK_CHAR);
    CHECK(i16i8 && u8i8 && u16i8 && chari8 && i32char && u32char);
    if (!(i16i8 && u8i8 && u16i8 && chari8 && i32char && u32char)) {
        arena_free(a);
        return;
    }

    /* LH-H2: a signed c_char needs the narrow helper too.  unsigned_kind()
       used to answer IK_COUNT for it, so the name came back with no body and
       the program below would not link.  Where c_char is unsigned the
       conversion is exact, so there is no helper to check. */
    i32cchar = m.c_char_signed ? chelp_cast_int(w, IK_I32, IK_C_CHAR) : NULL;
    u32cchar = m.c_char_signed ? chelp_cast_int(w, IK_U32, IK_C_CHAR) : NULL;
    CHECK(!m.c_char_signed || (i32cchar != NULL && u32cchar != NULL));
    if (m.c_char_signed && !(i32cchar && u32cchar)) {
        arena_free(a);
        return;
    }
    src = render(w);

    cct_puts(&b, "#include <craft_trap.h>\n");
    cct_puts(&b, src);
    cct_puts(&b, prelude_c);
    cct_puts(&b, "int main(void)\n{\n");
    add(&b, "    { volatile int x;\n"
            "      for (x = 0; x <= 255; x++)\n"
            "        TU_CALL(%s((uint8_t)x, \"t\", 1u, 1u), x < 128 ? x : x - 256);\n"
            "      for (x = -128; x <= 127; x++)\n"
            "        TU_CALL(%s((int16_t)x, \"t\", 1u, 1u), x);\n"
            "    }\n", u8i8, i16i8);
    add(&b,
        "    TU_CALL(%s((int16_t)128, \"t\", 1u, 1u), -128);\n"
        "    TU_CALL(%s((int16_t)300, \"t\", 1u, 1u), 44);\n"
        "    TU_CALL(%s((int16_t)-300, \"t\", 1u, 1u), -44);\n"
        "    TU_CALL(%s((int16_t)32767, \"t\", 1u, 1u), -1);\n"
        "    TU_CALL(%s((int16_t)-32768, \"t\", 1u, 1u), 0);\n"
        "    TU_CALL(%s((uint16_t)65535, \"t\", 1u, 1u), -1);\n"
        "    TU_CALL(%s((uint16_t)256, \"t\", 1u, 1u), 0);\n"
        "    TU_CALL(%s((uint16_t)300, \"t\", 1u, 1u), 44);\n"
        "    TU_CALL(%s((uint16_t)128, \"t\", 1u, 1u), -128);\n"
        "    TU_CALL(%s((uint32_t)0x41, \"t\", 1u, 1u), 65);\n"
        "    TU_CALL(%s((uint32_t)0xFF, \"t\", 1u, 1u), -1);\n"
        "    TU_CALL(%s((uint32_t)0x1F600, \"t\", 1u, 1u), 0);\n",
        i16i8, i16i8, i16i8, i16i8, i16i8, u16i8, u16i8, u16i8, u16i8, chari8, chari8, chari8);
    add(&b,
        "    TU_CALL(%s((int32_t)0, \"t\", 1u, 1u), 0);\n"
        "    TU_CALL(%s((int32_t)0x41, \"t\", 1u, 1u), 0x41);\n"
        "    TU_CALL(%s((int32_t)0xD7FF, \"t\", 1u, 1u), 0xD7FF);\n"
        "    TU_CALL(%s((int32_t)0xE000, \"t\", 1u, 1u), 0xE000);\n"
        "    TU_CALL(%s((int32_t)0x10FFFF, \"t\", 1u, 1u), 0x10FFFF);\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((int32_t)-1, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((int32_t)0xD800, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((int32_t)0xDFFF, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((int32_t)0x110000, \"t\", 1u, 1u));\n"
        "    TU_CALL(%s((uint32_t)0x41, \"t\", 1u, 1u), 0x41);\n"
        "    TU_CALL(%s((uint32_t)0x10FFFF, \"t\", 1u, 1u), 0x10FFFF);\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((uint32_t)0xD800, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_INT_CONV, %s((uint32_t)0x110000, \"t\", 1u, 1u));\n",
        i32char, i32char, i32char, i32char, i32char, i32char, i32char, i32char, i32char,
        u32char, u32char, u32char, u32char);
    if (i32cchar != NULL && u32cchar != NULL) {
        /* the C compiler's own conversion is the oracle: value mod 256,
           read in c_char's signedness */
        add(&b,
            "    { volatile int x;\n"
            "      for (x = -300; x <= 300; x++)\n"
            "        TU_CALL(%s((int32_t)x, \"t\", 1u, 1u), (int)(char)(uint8_t)x);\n"
            "      for (x = -300; x <= 300; x++)\n"
            "        TU_CALL(%s((uint32_t)(uintptr_t)(intptr_t)x, \"t\", 1u, 1u),"
            " (int)(char)(uint8_t)x);\n"
            "    }\n", i32cchar, u32cchar);
    }
    cct_puts(&b, "done:\n    return sc_err;\n}\n");

    CHECK(run_c(b.p, "cast") == 0);
    free(src);
    cct_buf_free(&b);
    arena_free(a);
}

static void test_f2i(void) {
    Arena *a;
    LayoutModel m;
    Cw *w = mk_w(&a, &m);
    const char *i8, *u8, *i32, *u32, *i64, *u64, *u8f;
    char *src;
    CctBuf b = { 0 };

    i8 = chelp_f2i(w, IK_I8, false);
    u8 = chelp_f2i(w, IK_U8, false);
    i32 = chelp_f2i(w, IK_I32, false);
    u32 = chelp_f2i(w, IK_U32, false);
    i64 = chelp_f2i(w, IK_I64, false);
    u64 = chelp_f2i(w, IK_U64, false);
    u8f = chelp_f2i(w, IK_U8, true);
    CHECK(i8 && u8 && i32 && u32 && i64 && u64 && u8f);
    if (!(i8 && u8 && i32 && u32 && i64 && u64 && u8f)) {
        arena_free(a);
        return;
    }
    src = render(w);

    cct_puts(&b, "#include <craft_trap.h>\n");
    cct_puts(&b, src);
    cct_puts(&b, prelude_c);
    cct_puts(&b, "int main(void)\n{\n");
    add(&b,
        "    TU_CALL(%s(-128.0, \"t\", 1u, 1u), -128);\n"
        "    TU_CALL(%s(127.9, \"t\", 1u, 1u), 127);\n"
        "    TU_CALL(%s(-128.9, \"t\", 1u, 1u), -128);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-129.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(128.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_NAN, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_INF, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-TU_INF, \"t\", 1u, 1u));\n",
        i8, i8, i8, i8, i8, i8, i8, i8);
    add(&b,
        "    TU_CALL(%s(-0.5, \"t\", 1u, 1u), 0);\n"
        "    TU_CALL(%s(255.9, \"t\", 1u, 1u), 255);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-1.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(256.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_NAN, \"t\", 1u, 1u));\n",
        u8, u8, u8, u8, u8);
    add(&b,
        "    TU_CALL(%s(1.9, \"t\", 1u, 1u), 1);\n"
        "    TU_CALL(%s(-1.9, \"t\", 1u, 1u), -1);\n"
        "    TU_CALL(%s(2147483647.0, \"t\", 1u, 1u), 2147483647);\n"
        "    TU_CALL(%s(-2147483648.0, \"t\", 1u, 1u), (-2147483647L - 1));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-2147483649.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(2147483648.0, \"t\", 1u, 1u));\n",
        i32, i32, i32, i32, i32, i32);
    add(&b,
        "    TU_CALLU(%s(0.0, \"t\", 1u, 1u), 0u);\n"
        "    TU_CALLU(%s(4294967295.0, \"t\", 1u, 1u), 4294967295u);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-1.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(4294967296.0, \"t\", 1u, 1u));\n",
        u32, u32, u32, u32);
    add(&b,
        "    TU_CALL(%s(-9223372036854775808.0, \"t\", 1u, 1u), (-9223372036854775807LL - 1));\n"
        "    TU_CALL(%s(9223372036854774784.0, \"t\", 1u, 1u), 9223372036854774784LL);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(9223372036854775808.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_INF, \"t\", 1u, 1u));\n",
        i64, i64, i64, i64);
    add(&b,
        "    TU_CALLU(%s(-0.5, \"t\", 1u, 1u), 0u);\n"
        "    TU_CALLU(%s(3.9, \"t\", 1u, 1u), 3u);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(-1.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(18446744073709551616.0, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_NAN, \"t\", 1u, 1u));\n",
        u64, u64, u64, u64, u64);
    add(&b,
        "    TU_CALL(%s(-0.5f, \"t\", 1u, 1u), 0);\n"
        "    TU_CALL(%s(255.9f, \"t\", 1u, 1u), 255);\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(256.0f, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_NANF, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_FLOAT_CONV, %s(TU_INFF, \"t\", 1u, 1u));\n",
        u8f, u8f, u8f, u8f, u8f);
    cct_puts(&b, "done:\n    return sc_err;\n}\n");

    CHECK(run_c(b.p, "f2i") == 0);
    free(src);
    cct_buf_free(&b);
    arena_free(a);
}

static void test_index(void) {
    Arena *a;
    LayoutModel m;
    Cw *w = mk_w(&a, &m);
    const char *i8, *u8, *i32;
    char *src;
    CctBuf b = { 0 };

    i8 = chelp_index(w, IK_I8);
    u8 = chelp_index(w, IK_U8);
    i32 = chelp_index(w, IK_I32);
    CHECK(i8 && u8 && i32);
    if (!(i8 && u8 && i32)) {
        arena_free(a);
        return;
    }
    src = render(w);

    cct_puts(&b, "#include <craft_trap.h>\n");
    cct_puts(&b, src);
    cct_puts(&b, prelude_c);
    cct_puts(&b, "int main(void)\n{\n");
    add(&b, "    { volatile int i;\n"
            "      for (i = -128; i <= 127; i++) {\n"
            "        if (i < 0) {\n"
            "          TU_TRAP(SC_TRAP_BOUNDS, %s((int8_t)i, (size_t)128, \"t\", 1u, 1u));\n"
            "          if (sc_bneg != 1 || sc_bmag != (uint64_t)(0 - i) || sc_ilen != 128u)\n"
            "            TU_FAIL();\n"
            "        } else {\n"
            "          TU_CALL(%s((int8_t)i, (size_t)128, \"t\", 1u, 1u), i);\n"
            "        }\n"
            "      }\n"
            "    }\n", i8, i8);
    add(&b, "    { volatile int i;\n"
            "      for (i = 0; i <= 255; i++)\n"
            "        TU_CALL(%s((uint8_t)i, (size_t)256, \"t\", 1u, 1u), i);\n"
            "    }\n", u8);
    add(&b,
        "    TU_TRAP(SC_TRAP_BOUNDS, %s((int8_t)3, (size_t)3, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_BOUNDS, %s((uint8_t)4, (size_t)4, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_BOUNDS, %s((uint8_t)200, (size_t)4, \"t\", 1u, 1u));\n"
        "    TU_CALL(%s((int32_t)9, (size_t)10, \"t\", 1u, 1u), 9);\n"
        "    TU_TRAP(SC_TRAP_BOUNDS, %s((int32_t)-1, (size_t)10, \"t\", 1u, 1u));\n"
        "    TU_TRAP(SC_TRAP_BOUNDS, %s((int32_t)10, (size_t)10, \"t\", 1u, 1u));\n"
        "    sc_hit = 0;\n"
        "    if (setjmp(sc_jb) == 0) { (void)%s((int32_t)-5, (size_t)10, \"t\", 1u, 1u); TU_FAIL(); }\n"
        "    if (sc_bneg != 1 || sc_bmag != 5u || sc_ilen != 10u) TU_FAIL();\n",
        i8, u8, u8, i32, i32, i32, i32);
    cct_puts(&b, "done:\n    return sc_err;\n}\n");

    CHECK(run_c(b.p, "index") == 0);
    free(src);
    cct_buf_free(&b);
    arena_free(a);
}

int main(void) {
    snprintf(incdir, sizeof incdir, "/tmp/craft-m6b-b45-%ld", (long)getpid());
    snprintf(incflag, sizeof incflag, "-I%s", incdir);
    write_trap_hdr();
    setenv("TMPDIR", incdir, 1);

    test_shift();
    test_cast();
    test_f2i();
    test_index();

    TEST_MAIN_END()
}
