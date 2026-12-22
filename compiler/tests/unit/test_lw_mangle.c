#include "harness.h"
#include "base/arena.h"
#include "lower/mangle.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void chk_dw(const char *name, const char *want) {
    char out[1024];
    size_t n = demangle(name, out, sizeof out);

    if (strcmp(out, want) != 0) {
        fprintf(stderr, "%s: demangle(%s) = \"%s\", want \"%s\"\n",
                __FILE__, name, out, want);
        sc_fails++;
    }
    if (n != strlen(want)) {
        fprintf(stderr, "%s: demangle(%s) length %zu, want %zu\n",
                __FILE__, name, n, strlen(want));
        sc_fails++;
    }
}

static void expect(Mangler *m, const char *mw, const char *dw) {
    const char *got = mg_finish(m);

    if (strcmp(got, mw) != 0) {
        fprintf(stderr, "%s: mangle = \"%s\", want \"%s\"\n", __FILE__, got, mw);
        sc_fails++;
    }
    chk_dw(got, dw);
}

static const char *const prim[] = {
    "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64",
    "usize", "isize", "char", "c_char", "c_long", "c_ulonglong"
};
#define NPRIM (sizeof prim / sizeof prim[0])

static void helpers(Mangler *m) {
    size_t i, j;
    char mg[64], dw[64];

    for (i = 0; i < NPRIM; i++) {
        const char *p = prim[i];
        size_t pn = strlen(p);

        mg_reset(m);
        mg_helper(m, "div");
        mg_gen_begin(m);
        mg_arg_prim(m, p);
        mg_gen_end(m);
        snprintf(mg, sizeof mg, "sc_H3divGP%zu%sE", pn, p);
        snprintf(dw, sizeof dw, "div<%s>", p);
        expect(m, mg, dw);

        mg_reset(m);
        mg_helper(m, "rem");
        mg_gen_begin(m);
        mg_arg_prim(m, p);
        mg_gen_end(m);
        snprintf(mg, sizeof mg, "sc_H3remGP%zu%sE", pn, p);
        snprintf(dw, sizeof dw, "rem<%s>", p);
        expect(m, mg, dw);

        mg_reset(m);
        mg_helper(m, "index");
        mg_gen_begin(m);
        mg_arg_prim(m, p);
        mg_gen_end(m);
        snprintf(mg, sizeof mg, "sc_H5indexGP%zu%sE", pn, p);
        snprintf(dw, sizeof dw, "index<%s>", p);
        expect(m, mg, dw);
    }

    for (i = 0; i < NPRIM; i++) {
        for (j = 0; j < NPRIM; j++) {
            const char *v = prim[i], *c = prim[j];
            size_t vn = strlen(v), cn = strlen(c);

            mg_reset(m);
            mg_helper(m, "shl");
            mg_gen_begin(m);
            mg_arg_prim(m, v);
            mg_arg_prim(m, c);
            mg_gen_end(m);
            snprintf(mg, sizeof mg, "sc_H3shlGP%zu%sP%zu%sE", vn, v, cn, c);
            snprintf(dw, sizeof dw, "shl<%s, %s>", v, c);
            expect(m, mg, dw);

            mg_reset(m);
            mg_helper(m, "shr");
            mg_gen_begin(m);
            mg_arg_prim(m, v);
            mg_arg_prim(m, c);
            mg_gen_end(m);
            snprintf(mg, sizeof mg, "sc_H3shrGP%zu%sP%zu%sE", vn, v, cn, c);
            snprintf(dw, sizeof dw, "shr<%s, %s>", v, c);
            expect(m, mg, dw);
        }
    }

    for (i = 0; i < NPRIM; i++) {
        for (j = 0; j < 2; j++) {
            const char *t = prim[i], *f = j ? "f64" : "f32";
            size_t tn = strlen(t), fn = strlen(f);

            mg_reset(m);
            mg_helper(m, "f2i");
            mg_gen_begin(m);
            mg_arg_prim(m, t);
            mg_arg_prim(m, f);
            mg_gen_end(m);
            snprintf(mg, sizeof mg, "sc_H3f2iGP%zu%sP%zu%sE", tn, t, fn, f);
            snprintf(dw, sizeof dw, "f2i<%s, %s>", t, f);
            expect(m, mg, dw);
        }
    }

    for (i = 0; i < NPRIM; i++) {
        for (j = 0; j < NPRIM; j++) {
            const char *f = prim[i], *t = prim[j];
            size_t fn = strlen(f), tn = strlen(t);

            mg_reset(m);
            mg_helper(m, "cast");
            mg_gen_begin(m);
            mg_arg_prim(m, f);
            mg_arg_prim(m, t);
            mg_gen_end(m);
            snprintf(mg, sizeof mg, "sc_H4castGP%zu%sP%zu%sE", fn, f, tn, t);
            snprintf(dw, sizeof dw, "cast<%s, %s>", f, t);
            expect(m, mg, dw);
        }
    }
}

static uint64_t rnd_state = UINT64_C(0x9e3779b97f4a7c15);

static uint64_t rnd_u64(void) {
    uint64_t x = rnd_state;

    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rnd_state = x;
    return x;
}

static size_t rnd_below(size_t n) {
    return (size_t)(rnd_u64() % n);
}

/* '-' and a literal "_2d" decode alike (plan gap: reversible only under that
   qualification), so generated components never contain "_2d".  The length
   prefix is read greedily, so a component may not start with a digit either;
   identifiers start with a letter or '_' anyway. */
static void rnd_comp(char *dst, bool dash) {
    static const char start[] = "abcdefghijklmnopqrstuvwxyz_";
    static const char alnum[] = "abcdefghijklmnopqrstuvwxyz0123456789_";
    size_t len, i;

    for (;;) {
        len = 1 + rnd_below(8);
        dst[0] = start[rnd_below(sizeof start - 1)];
        for (i = 1; i < len; i++)
            dst[i] = (dash && rnd_below(7) == 0)
                         ? '-'
                         : alnum[rnd_below(sizeof alnum - 1)];
        dst[len] = 0;
        if (strstr(dst, "_2d") == NULL)
            return;
    }
}

static void round_trip(Mangler *m) {
    enum { ROUND = 10000 };
    char canon[128], comp[16], dw[200], want[256];
    int it;

    for (it = 0; it < ROUND; it++) {
        size_t nc = 1 + rnd_below(4), k, pos = 0, dpos = 0;
        const char *name;
        canon[0] = 0;
        dw[0] = 0;
        for (k = 0; k < nc; k++) {
            char c[16];

            rnd_comp(c, true);
            if (k != 0) {
                canon[pos++] = '/';
                dw[dpos++] = '.';
            }
            pos += (size_t)snprintf(canon + pos, sizeof canon - pos, "%s", c);
            dpos += (size_t)snprintf(dw + dpos, sizeof dw - dpos, "%s", c);
        }
        rnd_comp(comp, false);
        snprintf(want, sizeof want, "%s.%s", dw, comp);

        mg_reset(m);
        mg_unit_path(m, canon);
        mg_comp(m, MK_FN, comp);
        name = mg_finish(m);
        chk_dw(name, want);
    }
}

int main(void) {
    Arena *a = arena_new();
    Mangler *m = mg_new(a);

    mg_reset(m);
    mg_unit_path(m, "geom/shapes.craft");
    mg_comp(m, MK_TYPE, "Circle");
    mg_comp(m, MK_METHOD, "area");
    expect(m, "sc_U4geomU6shapesU5craftT6CircleM4area",
           "geom.shapes.craft.Circle.area");

    mg_reset(m);
    mg_unit_path(m, "main.craft");
    mg_comp(m, MK_FN, "int");
    expect(m, "sc_U4mainU5craftF3int", "main.craft.int");

    mg_reset(m);
    mg_unit_path(m, "gen/x.craft");
    mg_comp(m, MK_FN, "foo");
    mg_gen_begin(m);
    mg_arg_type(m, "sc_U4geomU6shapesU5craftT6Circle");
    mg_arg_prim(m, "i32");
    mg_arg_const(m, -5, false);
    mg_arg_const(m, 300, true);
    mg_gen_end(m);
    expect(m, "sc_U3genU1xU5craftF3fooGU4geomU6shapesU5craftT6CircleP3i32Cn5C300E",
           "gen.x.craft.foo<geom.shapes.craft.Circle, i32, -5, 300>");

    mg_reset(m);
    mg_unit_path(m, "i.craft");
    mg_comp(m, MK_FN, "f");
    mg_gen_begin(m);
    mg_arg_const(m, INT64_MIN, false);
    mg_arg_const(m, -1, true);
    mg_gen_end(m);
    expect(m, "sc_U1iU5craftF1fGCn9223372036854775808C18446744073709551615E",
           "i.craft.f<-9223372036854775808, 18446744073709551615>");

    mg_reset(m);
    mg_unit_path(m, "my-lib/x-y.craft");
    mg_comp(m, MK_FN, "f");
    expect(m, "sc_U8my_2dlibU5x_2dyU5craftF1f", "my-lib.x-y.craft.f");

    helpers(m);
    round_trip(m);

    arena_free(a);
    TEST_MAIN_END()
}
