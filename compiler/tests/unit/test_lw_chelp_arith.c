#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "cctest.h"
#include "base/arena.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/cwriter.h"
#include "sema/tcfg.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Generated helpers: wrapping + - * neg not for every IntKind, and div / rem
   for every IntKind.  The generated C is checked against a reference model
   computed there with uint64_t (raw bit patterns) and int64_t (sign-extended
   operands) arithmetic.  The trap sites report through a recording stub. */

enum { OP_ADD, OP_SUB, OP_MUL, OP_NEG, OP_NOT, OP_DIV, OP_REM, OP_COUNT };

static const char opname[OP_COUNT][4] = { "add", "sub", "mul", "neg", "not", "div", "rem" };

static void addf(CctBuf *b, const char *f, ...) {
    char t[8192];
    va_list ap;

    va_start(ap, f);
    vsnprintf(t, sizeof t, f, ap);
    va_end(ap);
    cct_puts(b, t);
}

static uint64_t kmask(const CInt *ci) {
    return ci->bits >= 64 ? UINT64_MAX : (UINT64_C(1) << ci->bits) - 1u;
}

static uint64_t ksignbit(const CInt *ci) {
    return ci->bits >= 64 ? UINT64_C(1) << 63 : UINT64_C(1) << (ci->bits - 1);
}

static void push(uint64_t *v, size_t *n, uint64_t x, uint64_t mask) {
    x &= mask;
    for (size_t i = 0; i < *n; i++)
        if (v[i] == x)
            return;
    v[(*n)++] = x;
}

static size_t sample_vals(uint64_t *v, const CInt *ci, uint64_t mask) {
    uint64_t sb = ksignbit(ci);
    uint64_t fixed[] = { 0, 1, 2, 3, mask, mask - 1, mask - 2, sb, sb - 1, sb + 1, sb - 2, mask >> 1 };
    size_t n = 0;
    uint64_t st = UINT64_C(0x9E3779B97F4A7C15) ^ (uint64_t)ci->bits;

    if (ci->bits <= 8) {
        for (uint64_t x = 0; x <= mask; x++)
            v[n++] = x;
        return n;
    }
    for (size_t i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
        push(v, &n, fixed[i], mask);
    for (int i = 0; i < 24; i++) {
        st ^= st << 13;
        st ^= st >> 7;
        st ^= st << 17;
        push(v, &n, st, mask);
    }
    return n;
}

static void emit_vals(CctBuf *b, const uint64_t *v, size_t n) {
    cct_puts(b, "    static const uint64_t v[] = {\n       ");
    for (size_t i = 0; i < n; i++)
        addf(b, " 0x%llxULL,", (unsigned long long)v[i]);
    cct_puts(b, "\n    };\n");
}

static void emit_bin(CctBuf *body, CctBuf *runs, const char *name, const char *tag, int k,
                     const CInt *ci, const char *expr, const char *want, const char *skip) {
    uint64_t mask = kmask(ci);
    uint64_t sb = ksignbit(ci);
    uint64_t v[512];
    size_t nv;

    addf(body, "static int %s(void)\n{\n", name);
    if (ci->bits <= 8) {
        for (uint64_t x = 0; x <= mask; x++)
            v[x] = x;
        nv = (size_t)mask + 1;
    } else {
        nv = sample_vals(v, ci, mask);
    }
    emit_vals(body, v, nv);
    addf(body, "    const uint64_t mask = 0x%llxULL;\n", (unsigned long long)mask);
    addf(body, "    const uint64_t sb = 0x%llxULL;\n", (unsigned long long)sb);
    addf(body, "    const size_t n = sizeof v / sizeof v[0];\n\n");
    cct_puts(body, "    (void)mask; (void)sb;\n");
    cct_puts(body, "    for (size_t i = 0; i < n; i++)\n"
                   "        for (size_t j = 0; j < n; j++) {\n"
                   "            uint64_t ra = v[i], rb = v[j];\n");
    if (skip)
        addf(body, "%s", skip);
    addf(body, "            %s a = (%s)ra, b = (%s)rb;\n", ci->ctype, ci->ctype, ci->ctype);
    addf(body, "            uint64_t x = (uint64_t)(%s) & mask;\n", expr);
    addf(body, "            uint64_t w = %s;\n", want);
    cct_puts(body, "            if (x != w) {\n");
    addf(body, "                printf(\"%s/%d: a=%%llu b=%%llu got=%%llu want=%%llu\\n\", "
               "(unsigned long long)ra, (unsigned long long)rb, "
               "(unsigned long long)x, (unsigned long long)w);\n",
         tag, k);
    cct_puts(body, "                return 1;\n            }\n        }\n    return 0;\n}\n\n");
    addf(runs, "    RUN(%s);\n", name);
}

static void emit_un(CctBuf *body, CctBuf *runs, const char *name, int k, const CInt *ci,
                    const char *expr, const char *want) {
    uint64_t v[512];
    uint64_t mask = kmask(ci);
    size_t nv = sample_vals(v, ci, mask);

    addf(body, "static int %s(void)\n{\n", name);
    emit_vals(body, v, nv);
    addf(body, "    const uint64_t mask = 0x%llxULL;\n", (unsigned long long)mask);
    addf(body, "    const size_t n = sizeof v / sizeof v[0];\n\n");
    cct_puts(body, "    (void)mask;\n");
    cct_puts(body, "    for (size_t i = 0; i < n; i++) {\n"
                   "            uint64_t ra = v[i];\n");
    addf(body, "            %s a = (%s)ra;\n", ci->ctype, ci->ctype);
    addf(body, "            uint64_t x = (uint64_t)(%s) & mask;\n", expr);
    addf(body, "            uint64_t w = %s;\n", want);
    cct_puts(body, "            if (x != w) {\n");
    addf(body, "                printf(\"%s/%d: a=%%llu got=%%llu want=%%llu\\n\", "
               "(unsigned long long)ra, (unsigned long long)x, (unsigned long long)w);\n",
         opname[4], k);
    cct_puts(body, "                return 1;\n            }\n        }\n    return 0;\n}\n\n");
    addf(runs, "    RUN(%s);\n", name);
}

static void emit_kind(Cw *w, int k, const CInt *ci, CctBuf *body, CctBuf *runs) {
    uint64_t mask = kmask(ci);
    uint64_t sb = ksignbit(ci);
    char name[64], expr[256], want[256], skip[160];
    const char *e;

    addf(body, "/* kind %d: %s (%d bits, %s) */\n\n", k, ci->ctype, ci->bits,
         ci->is_signed ? "signed" : "unsigned");

    e = chelp_wrap(w, (IntKind)k, '+', "a", "b");
    snprintf(name, sizeof name, "op_add_%d", k);
    snprintf(want, sizeof want, "(ra + rb) & mask");
    emit_bin(body, runs, name, "add", k, ci, e, want, NULL);

    e = chelp_wrap(w, (IntKind)k, '-', "a", "b");
    snprintf(name, sizeof name, "op_sub_%d", k);
    snprintf(want, sizeof want, "(ra - rb) & mask");
    emit_bin(body, runs, name, "sub", k, ci, e, want, NULL);

    e = chelp_wrap(w, (IntKind)k, '*', "a", "b");
    snprintf(name, sizeof name, "op_mul_%d", k);
    snprintf(want, sizeof want, "(ra * rb) & mask");
    emit_bin(body, runs, name, "mul", k, ci, e, want, NULL);

    e = chelp_neg(w, (IntKind)k, "a");
    snprintf(name, sizeof name, "op_neg_%d", k);
    snprintf(want, sizeof want, "(UINT64_C(0) - ra) & mask");
    emit_un(body, runs, name, k, ci, e, want);

    e = chelp_not(w, (IntKind)k, "a");
    snprintf(name, sizeof name, "op_not_%d", k);
    snprintf(want, sizeof want, "(~ra) & mask");
    emit_un(body, runs, name, k, ci, e, want);

    if (ci->is_signed) {
        snprintf(skip, sizeof skip,
                 "            if (rb == 0) continue;\n"
                 "            if (ra == 0x%llxULL && rb == 0x%llxULL) continue;\n",
                 (unsigned long long)sb, (unsigned long long)mask);
        snprintf(want, sizeof want, "(uint64_t)(sx(ra, %du) / sx(rb, %du)) & mask",
                 ci->bits, ci->bits);
    } else {
        snprintf(skip, sizeof skip, "            if (rb == 0) continue;\n");
        snprintf(want, sizeof want, "ra / rb");
    }
    e = chelp_div(w, (IntKind)k, false);
    snprintf(name, sizeof name, "op_div_%d", k);
    snprintf(expr, sizeof expr, "%s(a, b, \"gen.c\", 17u, 5u)", e);
    emit_bin(body, runs, name, "div", k, ci, expr, want, skip);

    if (ci->is_signed)
        snprintf(want, sizeof want, "(uint64_t)(sx(ra, %du) %% sx(rb, %du)) & mask",
                 ci->bits, ci->bits);
    else
        snprintf(want, sizeof want, "ra %% rb");
    e = chelp_div(w, (IntKind)k, true);
    snprintf(name, sizeof name, "op_rem_%d", k);
    snprintf(expr, sizeof expr, "%s(a, b, \"gen.c\", 17u, 5u)", e);
    emit_bin(body, runs, name, "rem", k, ci, expr, want, skip);

    /* trap sites through the recording stub */
    {
        const char *dn = chelp_div(w, (IntKind)k, false);
        const char *rn = chelp_div(w, (IntKind)k, true);

        addf(body,
             "static int trp_divzero_%d(void)\n{\n"
             "    %s a = (%s)1, b = (%s)0;\n"
             "    trp_reset();\n"
             "    if (setjmp(trp_jb) == 0) { (void)%s(a, b, \"gen.c\", 2u, 3u); return 1; }\n"
             "    if (trp_n != 1 || trp_kind != SC_TRAP_DIV_ZERO || trp_nv != 2) return 2;\n"
             "    if (trp_what == NULL || strcmp(trp_what, \"division by zero\") != 0) return 3;\n"
             "    return 0;\n}\n\n",
             k, ci->ctype, ci->ctype, ci->ctype, dn);
        addf(runs, "    RUN(trp_divzero_%d);\n", k);

        addf(body,
             "static int trp_remzero_%d(void)\n{\n"
             "    %s a = (%s)1, b = (%s)0;\n"
             "    trp_reset();\n"
             "    if (setjmp(trp_jb) == 0) { (void)%s(a, b, \"gen.c\", 2u, 3u); return 1; }\n"
             "    if (trp_n != 1 || trp_kind != SC_TRAP_REM_ZERO || trp_nv != 2) return 2;\n"
             "    if (trp_what == NULL || strcmp(trp_what, \"remainder by zero\") != 0) return 3;\n"
             "    return 0;\n}\n\n",
             k, ci->ctype, ci->ctype, ci->ctype, rn);
        addf(runs, "    RUN(trp_remzero_%d);\n", k);

        if (ci->is_signed) {
            addf(body,
                 "static int trp_divovf_%d(void)\n{\n"
                 "    %s a = (%s)0x%llxULL, b = (%s)0x%llxULL;\n"
                 "    trp_reset();\n"
                 "    if (setjmp(trp_jb) == 0) { (void)%s(a, b, \"gen.c\", 2u, 3u); return 1; }\n"
                 "    if (trp_n != 1 || trp_kind != SC_TRAP_DIV_OVERFLOW || trp_nv != 2) return 2;\n"
                 "    if (trp_what == NULL || strcmp(trp_what, \"division overflow (MIN / -1)\") != 0) return 3;\n"
                 "    if (trp_a.neg != 1 || trp_a.mag != 0x%llxULL) return 4;\n"
                 "    if (trp_b.neg != 1 || trp_b.mag != 1) return 5;\n"
                 "    return 0;\n}\n\n",
                 k, ci->ctype, ci->ctype, (unsigned long long)sb,
                 ci->ctype, (unsigned long long)mask, dn,
                 (unsigned long long)sb);
            addf(runs, "    RUN(trp_divovf_%d);\n", k);

            addf(body,
                 "static int trp_removf_%d(void)\n{\n"
                 "    %s a = (%s)0x%llxULL, b = (%s)0x%llxULL;\n"
                 "    trp_reset();\n"
                 "    if (setjmp(trp_jb) == 0) { (void)%s(a, b, \"gen.c\", 2u, 3u); return 1; }\n"
                 "    if (trp_n != 1 || trp_kind != SC_TRAP_REM_OVERFLOW || trp_nv != 2) return 2;\n"
                 "    if (trp_what == NULL || strcmp(trp_what, \"remainder overflow (MIN %% -1)\") != 0) return 3;\n"
                 "    if (trp_a.neg != 1 || trp_a.mag != 0x%llxULL) return 4;\n"
                 "    if (trp_b.neg != 1 || trp_b.mag != 1) return 5;\n"
                 "    return 0;\n}\n\n",
                 k, ci->ctype, ci->ctype, (unsigned long long)sb,
                 ci->ctype, (unsigned long long)mask, rn,
                 (unsigned long long)sb);
            addf(runs, "    RUN(trp_removf_%d);\n", k);
        }
    }
}

static const char trap_hdr[] =
    "#ifndef SAFEC_TEST_TRAP_H\n"
    "#define SAFEC_TEST_TRAP_H\n"
    "#include <stddef.h>\n"
    "#include <stdint.h>\n"
    "#if defined(__GNUC__) || defined(__clang__)\n"
    "#define SC_NORETURN __attribute__((noreturn))\n"
    "#else\n"
    "#define SC_NORETURN\n"
    "#endif\n"
    "typedef enum { SC_TRAP_DIV_ZERO = 1, SC_TRAP_DIV_OVERFLOW, SC_TRAP_REM_ZERO,"
    " SC_TRAP_REM_OVERFLOW,\n"
    "               SC_TRAP_SHIFT, SC_TRAP_FLOAT_CONV, SC_TRAP_INT_CONV, SC_TRAP_REQUIRES,\n"
    "               SC_TRAP_KEY_ABSENT, SC_TRAP_DROP, SC_TRAP_ALLOC, SC_TRAP_UNREACHABLE,\n"
    "               SC_TRAP_OVERFLOW, SC_TRAP_BOUNDS } sc_trap_kind;\n"
    "typedef struct { uint64_t mag; int neg; } sc_val;\n"
    "static inline sc_val sc_val_u(uint64_t v) { sc_val r; r.mag = v; r.neg = 0; return r; }\n"
    "static inline sc_val sc_val_s(int64_t v)"
    " { sc_val r; r.neg = v < 0; r.mag = r.neg ? 0 - (uint64_t)v : (uint64_t)v; return r; }\n"
    "SC_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,\n"
    "                            const char *what, int nvals, sc_val a, sc_val b);\n"
    "#endif\n";

static const char stub[] =
    "static jmp_buf trp_jb;\n"
    "static int trp_n, trp_kind, trp_nv;\n"
    "static const char *trp_what;\n"
    "static sc_val trp_a, trp_b;\n"
    "static void trp_reset(void) { trp_n = 0; trp_kind = 0; trp_nv = 0; trp_what = NULL; trp_a.mag = 0; trp_a.neg = 0; trp_b = trp_a; }\n"
    "SC_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,\n"
    "                            const char *what, int nv, sc_val a, sc_val b)\n"
    "{\n"
    "    (void)file; (void)line; (void)col;\n"
    "    trp_n++; trp_kind = kind; trp_what = what; trp_nv = nv; trp_a = a; trp_b = b;\n"
    "    longjmp(trp_jb, 1);\n"
    "}\n\n"
    "static int64_t sx(uint64_t r, unsigned bits)\n"
    "{\n"
    "    if (bits >= 64u) return (int64_t)r;\n"
    "    r &= (UINT64_C(1) << bits) - 1u;\n"
    "    if (r & (UINT64_C(1) << (bits - 1u)))\n"
    "        return -(int64_t)((UINT64_C(1) << bits) - r);\n"
    "    return (int64_t)r;\n"
    "}\n\n"
    "#define RUN(f) do { int e_ = (f)(); if (e_) { printf(\"FAIL %s -> %d\\n\", #f, e_); return 1; } } while (0)\n\n";

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static bool write_hdr(const char *dir) {
    char path[600];
    FILE *f;

    snprintf(path, sizeof path, "%s/safec_trap.h", dir);
    f = fopen(path, "w");
    if (!f)
        return false;
    fputs(trap_hdr, f);
    if (fclose(f) != 0)
        return false;
    return true;
}

static int compile_run(const char *src, const char *inc, const char *opt, const char *what) {
    static const char *base[] = {
        "-std=c11", "-O2", "-fsanitize=undefined", "-fno-sanitize-recover=all",
        "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-Wno-unknown-pragmas"
    };
    const char *flags[12];
    Cct t;
    size_t n = 0;
    int rc;

    for (size_t i = 0; i < sizeof base / sizeof base[0]; i++)
        flags[n++] = base[i];
    flags[1] = opt;
    flags[n++] = inc;
    if (!cct_init(&t)) {
        CHECK(0);
        return 1;
    }
    rc = cct_compile(&t, src, flags, n);
    if (rc != 0) {
        fprintf(stderr, "%s (%s): compile failed (%d): %s\n", what, opt, rc, t.err_text);
        cct_free(&t);
        CHECK(0);
        return 1;
    }
    rc = cct_run(&t);
    if (rc != 0) {
        fprintf(stderr, "%s (%s): run failed (%d): %s%s\n", what, opt, rc, t.err_text, t.out_text);
        cct_free(&t);
        CHECK(0);
        return 1;
    }
    cct_free(&t);
    return 0;
}

int main(void) {
    Arena *a = arena_new();
    TargetCfg tcfg;
    LayoutModel model;
    Cw *w;
    CctBuf body = { 0 }, runs = { 0 }, src = { 0 };
    char dir[] = "/tmp/safec-chelp-XXXXXX";
    char inc[600];
    char *rendered;
    int kinds = 0;

    cct_puts(&body, "");
    cct_puts(&runs, "");
    tcfg_host(&tcfg);
    layout_model_from(&tcfg, &model);
    w = cw_new(a, NULL, "gen.c", false);
    cw_set_model(w, &model);

    cw_include(w, "stdint.h", true);
    cw_include(w, "stddef.h", true);
    cw_include(w, "sys/types.h", true);
    cw_include(w, "setjmp.h", true);
    cw_include(w, "stdio.h", true);
    cw_include(w, "string.h", true);

    for (int k = 0; k < IK_COUNT; k++) {
        const CInt *ci = cint_get(&model, (IntKind)k);

        if (ci == NULL)
            continue;
        emit_kind(w, k, ci, &body, &runs);
        kinds++;
    }
    CHECK(kinds > 0);

    cct_puts(&src, "#define _POSIX_C_SOURCE 200809L\n");
    rendered = render(w);
    cct_puts(&src, rendered);
    cct_puts(&src, "\n");
    cct_puts(&src, stub);
    cct_puts(&src, body.p);
    cct_puts(&src, "int main(void)\n{\n");
    cct_puts(&src, runs.p);
    cct_puts(&src, "    puts(\"all arithmetic helper checks passed\");\n    return 0;\n}\n");

    if (!mkdtemp(dir)) {
        CHECK(0);
        goto out;
    }
    if (!write_hdr(dir)) {
        CHECK(0);
        goto out;
    }
    snprintf(inc, sizeof inc, "-I%s", dir);

    compile_run(src.p, inc, "-O0", "chelp arith");
    compile_run(src.p, inc, "-O2", "chelp arith");

out:
    free(rendered);
    cct_buf_free(&body);
    cct_buf_free(&runs);
    cct_buf_free(&src);
    arena_free(a);
    TEST_MAIN_END()
}
