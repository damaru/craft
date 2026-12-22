#define _POSIX_C_SOURCE 200809L

#include "driver/target.h"
#include "sema/fsutil.h"
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *render(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

static const char *targets_dir(void) {
    static char buf[4096];
    const char *repo = getenv("CRAFT_REPO");

    if (repo && *repo) {
        snprintf(buf, sizeof buf, "%s/compiler/targets", repo);
        if (fs_exists(buf))
            return buf;
    }
    return "targets";
}

/* Each preset must load from compiler/targets and carry the documented
 * architecture, OS, pointer width, hosted flag and endianness. */
static void load_preset(const char *name, TargetCfg *out) {
    Paths p = { 0 };
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);

    p.target_dir = (char *)targets_dir();
    CHECK(target_load(&p, name, out, d));
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    CHECK_EQ_STR(out->name, name);
    diags_free(d);
    srcmap_free(m);
}

static void parse_err(const char *text, const char *want) {
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    TargetCfg cfg;
    char *got;
    bool ok;

    tcfg_host(&cfg);
    ok = target_parse_text(text, strlen(text), "t.target", &cfg, d);
    CHECK(!ok);
    got = render(d);
    CHECK_EQ_STR(got, want);
    free(got);
    target_free(&cfg);
    diags_free(d);
    srcmap_free(m);
}

/* Documented AAPCS32 (arm32-none) sizes and alignments.  This table is
 * written from the AAPCS spec, not from the .target file. */
static const struct { const char *name; int idx; uint32_t size, align; } aapcs[] = {
    { "i8",         0,  1, 1 },
    { "i16",        1,  2, 2 },
    { "i32",        2,  4, 4 },
    { "i64",        3,  8, 8 },
    { "ptr",        4,  4, 4 },
    { "f32",        5,  4, 4 },
    { "f64",        6,  8, 8 },
    { "bool",       8,  1, 1 },
    { "fnptr",      9,  4, 4 },
    { "usize",     10,  4, 4 },
    { "isize",     11,  4, 4 },
    { "c_char",    12,  1, 1 },
    { "c_short",   13,  2, 2 },
    { "c_int",     14,  4, 4 },
    { "c_long",    15,  4, 4 },
    { "c_longlong",16,  8, 8 },
};

int main(void) {
    TargetCfg arm, a64, x64;
    size_t i;

    load_preset("arm32-none", &arm);
    CHECK_EQ_INT(arm.arch, ARCH_ARM32);
    CHECK_EQ_INT(arm.os, OS_FREESTANDING);
    CHECK_EQ_INT(arm.endian, END_LITTLE);
    CHECK_EQ_INT(arm.ptr_bits, 32);
    CHECK_EQ_INT(arm.usize_bits, 32);
    CHECK(!arm.hosted);
    CHECK_EQ_INT(arm.simd, SIMD_PORTABLE);
    for (i = 0; i < sizeof aapcs / sizeof aapcs[0]; i++) {
        CHECK_EQ_INT(arm.prim[aapcs[i].idx].size, aapcs[i].size);
        CHECK_EQ_INT(arm.prim[aapcs[i].idx].align, aapcs[i].align);
    }
    target_free(&arm);

    load_preset("linux-aarch64", &a64);
    CHECK_EQ_INT(a64.arch, ARCH_AARCH64);
    CHECK_EQ_INT(a64.os, OS_LINUX);
    CHECK_EQ_INT(a64.endian, END_LITTLE);
    CHECK_EQ_INT(a64.ptr_bits, 64);
    CHECK_EQ_INT(a64.usize_bits, 64);
    CHECK(a64.hosted);
    CHECK_EQ_STR(a64.binding_path[0], "boehm");
    CHECK_EQ_STR(a64.binding_path[1], "posix");
    CHECK_EQ_STR(a64.binding_path[2], "posix");
    CHECK_EQ_STR(a64.binding_path[3], "core-math");
    CHECK_EQ_INT(a64.prim[4].size, 8);    /* ptr */
    CHECK_EQ_INT(a64.prim[4].align, 8);
    CHECK_EQ_INT(a64.simd, SIMD_VECTOR_SIZE);
    target_free(&a64);

    load_preset("linux-x86_64", &x64);
    CHECK_EQ_INT(x64.arch, ARCH_X86_64);
    CHECK_EQ_INT(x64.os, OS_LINUX);
    CHECK_EQ_INT(x64.endian, END_LITTLE);
    CHECK_EQ_INT(x64.ptr_bits, 64);
    CHECK_EQ_INT(x64.usize_bits, 64);
    CHECK(x64.hosted);
    CHECK_EQ_STR(x64.binding_path[0], "boehm");
    CHECK_EQ_STR(x64.binding_path[1], "posix");
    CHECK_EQ_STR(x64.binding_path[2], "posix");
    CHECK_EQ_STR(x64.binding_path[3], "core-math");
    CHECK_EQ_INT(x64.prim[4].size, 8);
    CHECK_EQ_INT(x64.prim[4].align, 8);
    CHECK_EQ_INT(x64.prim[15].size, 8);   /* c_long */
    CHECK_EQ_INT(x64.prim[3].size, 8);    /* i64 */
    CHECK_EQ_INT(x64.simd, SIMD_VECTOR_SIZE);
    target_free(&x64);

    /* One bad line in the middle: the diagnostic must name the origin and
     * the physical line it came from. */
    parse_err("arch = arm32\n# note\nbogus = 1\n",
              "t.target:3:1: error: E114: target file: unknown key 'bogus'\n");
    parse_err("hosted =\n",
              "t.target:1:1: error: E114: target file: key 'hosted' needs a value\n");
    parse_err("hosted = 1\nhosted = 0\n",
              "t.target:2:1: error: E114: target file: duplicate key 'hosted'\n");
    parse_err("hosted = maybe\n",
              "t.target:1:1: error: E114: target file: key 'hosted' expects a bool, got 'maybe'\n");
    parse_err("poll_interval_ms = 0\n",
              "t.target:1:1: error: E114: target file: 'poll_interval_ms' must not be zero\n");

    TEST_MAIN_END()
}
