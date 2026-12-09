#include "harness.h"
#include "lower/cconst.h"
#include "lower/cwriter.h"
#include "lower/layout.h"
#include "sema/tcfg.h"
#include "base/arena.h"
#include "cctest.h"

#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const strict[] = { "-std=c11", "-pedantic", "-Werror" };

static Cw *mk_w(Arena **ap, LayoutModel *m) {
    TargetCfg t;
    Cw *w;

    *ap = arena_new();
    tcfg_host(&t);
    layout_model_from(&t, m);
    w = cw_new(*ap, NULL, "cconst.c", false);
    cw_set_model(w, m);
    return w;
}

static void add(CctBuf *b, const char *fmt, ...) {
    char tmp[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    cct_puts(b, tmp);
}

static void run_c(Cct *t, CctBuf *b, const char *what) {
    if (!cct_init(t)) {
        CHECK(0);
        return;
    }
    if (cct_compile(t, b->p, strict, 3) != 0) {
        fprintf(stderr, "%s: compile failed: %s\n", what, t->err_text);
        CHECK(0);
    } else if (cct_run(t) != 0) {
        fprintf(stderr, "%s: run failed: %s%s\n", what, t->err_text, t->out_text);
        CHECK(0);
    }
}

static void test_int_mins(Cw *w, const LayoutModel *m) {
    Cct t;
    CctBuf b = { 0 };
    int n = 0;

    cct_puts(&b, "#define _POSIX_C_SOURCE 200809L\n"
                 "#include <stdint.h>\n#include <stddef.h>\n#include <sys/types.h>\n"
                 "int main(void) {\n");
    for (int k = 0; k < IK_COUNT; k++) {
        const CInt *ci;
        uint64_t mag;
        const char *lit;

        if (k == IK_C_SSIZE && !m->has_c_ssize)
            continue;
        ci = cint_get(m, (IntKind)k);
        if (ci == NULL || !ci->is_signed)
            continue;
        mag = ci->bits >= 64 ? UINT64_C(1) << 63 : UINT64_C(1) << (ci->bits - 1);
        lit = cint_lit(w, (IntKind)k, mag, true);
        if (mag > (uint64_t)INT64_MAX)
            add(&b, "  if ((long long)(%s) != (long long)(-9223372036854775807LL - 1)) return %d;\n",
                lit, n + 1);
        else
            add(&b, "  if ((long long)(%s) != -%lluLL) return %d;\n",
                lit, (unsigned long long)mag, n + 1);
        n++;
    }
    cct_puts(&b, "  return 0;\n}\n");
    CHECK(n > 0);
    run_c(&t, &b, "int minima");
    cct_free(&t);
    cct_buf_free(&b);
}

static void test_int_maxes(Cw *w, const LayoutModel *m) {
    Cct t;
    CctBuf b = { 0 };
    int n = 0;

    cct_puts(&b, "#define _POSIX_C_SOURCE 200809L\n"
                 "#include <stdint.h>\n#include <stddef.h>\n#include <sys/types.h>\n"
                 "int main(void) {\n");
    for (int k = 0; k < IK_COUNT; k++) {
        const CInt *ci;
        uint64_t v;
        const char *lit;

        if (k == IK_C_SSIZE && !m->has_c_ssize)
            continue;
        ci = cint_get(m, (IntKind)k);
        if (ci == NULL || ci->is_signed)
            continue;
        if (k == IK_CHAR)
            v = UINT64_C(0x10FFFF);              /* char is a Unicode scalar value */
        else
            v = ci->bits >= 64 ? UINT64_MAX : (UINT64_C(1) << ci->bits) - 1;
        lit = cint_lit(w, (IntKind)k, v, false);
        add(&b, "  if ((unsigned long long)(%s) != %lluULL) return %d;\n",
            lit, (unsigned long long)v, n + 1);
        n++;
    }
    cct_puts(&b, "  return 0;\n}\n");
    CHECK(n > 0);
    run_c(&t, &b, "int maxima");
    cct_free(&t);
    cct_buf_free(&b);
}

static bool same_double(double a, double b) {
    uint64_t x, y;

    memcpy(&x, &a, sizeof x);
    memcpy(&y, &b, sizeof y);
    return x == y;
}

static bool same_float(float a, float b) {
    uint32_t x, y;

    memcpy(&x, &a, sizeof x);
    memcpy(&y, &b, sizeof y);
    return x == y;
}

static void check_rt(Cw *w, double v, bool is_f32) {
    const char *lit = cfloat_lit(w, v, is_f32);
    char buf[128];

    if (isnan(v)) {
        CHECK(strcmp(lit, "NAN") == 0);
        CHECK(isnan(strtod(lit, NULL)));
        return;
    }
    if (isinf(v)) {
        CHECK(strcmp(lit, signbit(v) ? "-INFINITY" : "INFINITY") == 0);
        CHECK(isinf(strtod(lit, NULL)));
        return;
    }
    if (is_f32) {
        size_t n = strlen(lit);

        CHECK(n > 1 && lit[n - 1] == 'f');
        memcpy(buf, lit, n - 1);
        buf[n - 1] = '\0';
        CHECK(same_float((float)v, (float)strtod(buf, NULL)));
    } else {
        CHECK(same_double(v, strtod(lit, NULL)));
    }
}

static uint64_t rng_state = UINT64_C(0x9E3779B97F4A7C15);

static uint64_t rnd64(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static void test_floats(Cw *w) {
    const double dspec[] = { 0.0, -0.0, 1e308, 5e-324, DBL_MAX, DBL_MIN };

    for (size_t i = 0; i < sizeof dspec / sizeof dspec[0]; i++)
        check_rt(w, dspec[i], false);
    check_rt(w, INFINITY, false);
    check_rt(w, -INFINITY, false);
    check_rt(w, NAN, false);
    for (int i = 0; i < 2000; i++) {
        uint64_t bits = rnd64();
        double v;

        memcpy(&v, &bits, sizeof v);
        if (isfinite(v))
            check_rt(w, v, false);
    }
    {
        const float fspec[] = { 0.0f, -0.0f, FLT_MAX, FLT_MIN };

        for (size_t i = 0; i < sizeof fspec / sizeof fspec[0]; i++)
            check_rt(w, (double)fspec[i], true);
    }
    check_rt(w, INFINITY, true);
    check_rt(w, -INFINITY, true);
    check_rt(w, NAN, true);
    for (int i = 0; i < 1000; i++) {
        uint32_t bits = (uint32_t)rnd64();
        float f;

        memcpy(&f, &bits, sizeof f);
        if (isfinite(f))
            check_rt(w, (double)f, true);
    }
}

static void test_bytes(Cw *w) {
    static const uint8_t bytes[] = {
        'a', 0x00, 0xff, '2', '\\', '"', 0x01, 'F', 0x7f, '?', '?', '/'
    };
    const char *lit = cstr_bytes(w, bytes, sizeof bytes);
    Cct t;
    CctBuf b = { 0 };

    CHECK(strstr(lit, "\" \"") != NULL);        /* "\x.." "digit" split present */
    cct_puts(&b, "#include <string.h>\nstatic const unsigned char want[] = {");
    for (size_t i = 0; i < sizeof bytes; i++)
        add(&b, "0x%02x,", bytes[i]);
    cct_puts(&b, "0x00};\nstatic const char s[] = ");
    cct_puts(&b, lit);
    cct_puts(&b, ";\nint main(void) {\n"
                 "  if (sizeof s != sizeof want) return 1;\n"
                 "  return memcmp(s, want, sizeof want) == 0 ? 0 : 2;\n}\n");
    run_c(&t, &b, "string bytes");
    cct_free(&t);
    cct_buf_free(&b);
}

int main(void) {
    Arena *a;
    LayoutModel m;
    Cw *w = mk_w(&a, &m);

    test_int_mins(w, &m);
    test_int_maxes(w, &m);
    test_floats(w);
    test_bytes(w);
    arena_free(a);
    TEST_MAIN_END();
}
