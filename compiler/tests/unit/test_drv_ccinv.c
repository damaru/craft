#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/ccinv.h"
#include "driver/options.h"
#include "driver/paths.h"
#include "driver/target.h"
#include "sema/fsutil.h"
#include "sema/hir.h"
#include "sema/tcfg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static SrcMap *test_map(void) {
    SrcMap *m = srcmap_new();

    srcmap_add(m, "test.craft", "", 0);
    return m;
}

static char *render(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

static void check_argv(const CcInv *inv, const char *const *want, size_t n) {
    size_t i;

    CHECK_EQ_INT(inv->argc, n);
    if (inv->argc != n)
        return;
    for (i = 0; i < n; i++)
        if (!inv->argv || !inv->argv[i] || strcmp(inv->argv[i], want[i]) != 0) {
            fprintf(stderr, "%s:%d: argv[%zu] got '%s', want '%s'\n",
                    __FILE__, __LINE__, i,
                    inv->argv && inv->argv[i] ? inv->argv[i] : "(null)",
                    want[i]);
            sc_fails++;
        }
    CHECK(inv->argv[n] == NULL);
}

static CcInfo mkcc(CcFamily fam, const char *path, const char *name) {
    CcInfo c;

    memset(&c, 0, sizeof c);
    c.fam = fam;
    c.path = (char *)path;
    c.name = (char *)name;
    return c;
}

static void compile_basic(void) {
    Options o;
    TargetCfg cfg;
    Paths p;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    const char *incs[] = { "/u1", "/rt/inc", "/u2" };
    const char *ccf[] = { "-O2" };
    const char *want[] = {
        "opt-cc", "-std=c99", "-Wno-unknown-pragmas", "-Wall", "-Wextra", "-pedantic", "-Werror",
        "-ffp-contract=off",
        "-I", "/u1", "-I", "/rt/inc", "-I", "/u2",
        "-O2", "-g", "-DFOO=1", "-fno-strict-aliasing", "-g1",
        "-c", "/src/main.c", "-o", "/out/main.o"
    };

    memset(&o, 0, sizeof o);
    memset(&p, 0, sizeof p);
    o.cc = "opt-cc";
    o.strict_c = true;
    o.incdirs = incs;
    o.nincdirs = 3;
    o.cc_flags = ccf;
    o.ncc_flags = 1;
    p.rt_include = (char *)"/rt/inc";
    tcfg_host(&cfg);
    CHECK_EQ_INT(tcfg_set(&cfg, "cflags", "-fno-strict-aliasing -g1"), 0);
    cc = mkcc(CC_GCC, "/usr/bin/gcc", "gcc");
    m = test_map();
    d = diags_new(m);
    setenv("CRAFT_CFLAGS", "-g -DFOO=1", 1);
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, &p, "/src/main.c", "/out/main.o",
                         FPM_STRICT, &inv, d));
    check_argv(&inv, want, sizeof want / sizeof want[0]);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    cc_inv_free(&inv);
    CHECK(inv.argv == NULL);
    CHECK_EQ_INT(inv.argc, 0);
    unsetenv("CRAFT_CFLAGS");
    target_free(&cfg);
    diags_free(d);
    srcmap_free(m);
}

static void program_and_family(void) {
    Options o;
    TargetCfg cfg;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    const char *want0[] = {
        "/cc/path", "-std=c99", "-Wno-unknown-pragmas", "-ffp-contract=off",
        "-c", "x.c", "-o", "x.o"
    };
    const char *wante[] = {
        "env-cc", "-std=c99", "-Wno-unknown-pragmas", "-ffp-contract=off",
        "-c", "x.c", "-o", "x.o"
    };
    const char *wanto[] = {
        "opt-cc", "-std=c99", "-Wno-unknown-pragmas", "-ffp-contract=off",
        "-c", "x.c", "-o", "x.o"
    };
    const char *wantcc[] = {
        "cc", "-std=c99", "-Wno-unknown-pragmas", "-c", "x.c", "-o", "x.o"
    };
    const char *wantmsvc[] = {
        "cl.exe", "-std=c99", "-Wno-unknown-pragmas", "-c", "x.c", "-o", "x.o"
    };

    memset(&o, 0, sizeof o);
    tcfg_host(&cfg);
    m = test_map();
    d = diags_new(m);

    /* No --cc and no CC: the probed compiler path is used. */
    unsetenv("CC");
    cc = mkcc(CC_GCC, "/cc/path", "gcc");
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "x.c", "x.o",
                         FPM_STRICT, &inv, d));
    check_argv(&inv, want0, sizeof want0 / sizeof want0[0]);
    cc_inv_free(&inv);

    /* The environment CC is next in precedence. */
    setenv("CC", "env-cc", 1);
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "x.c", "x.o",
                         FPM_STRICT, &inv, d));
    check_argv(&inv, wante, sizeof wante / sizeof wante[0]);
    cc_inv_free(&inv);

    /* --cc overrides both. */
    o.cc = "opt-cc";
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "x.c", "x.o",
                         FPM_STRICT, &inv, d));
    check_argv(&inv, wanto, sizeof wanto / sizeof wanto[0]);
    cc_inv_free(&inv);
    o.cc = NULL;
    unsetenv("CC");

    /* No compiler identity at all: "cc" and no FP flags. */
    {
        CcInfo none;

        memset(&none, 0, sizeof none);
        memset(&inv, 0, sizeof inv);
        CHECK(cc_inv_compile(&o, &cfg, &none, NULL, "x.c", "x.o",
                             FPM_STRICT, &inv, d));
        check_argv(&inv, wantcc, sizeof wantcc / sizeof wantcc[0]);
        cc_inv_free(&inv);
    }

    /* A family with no -ffp-contract flag gets none. */
    cc = mkcc(CC_MSVC, "cl.exe", "msvc");
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "x.c", "x.o",
                         FPM_STRICT, &inv, d));
    check_argv(&inv, wantmsvc, sizeof wantmsvc / sizeof wantmsvc[0]);
    cc_inv_free(&inv);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);

    target_free(&cfg);
    diags_free(d);
    srcmap_free(m);
}

static void relaxed_modes(void) {
    Options o;
    TargetCfg cfg;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    const char *want_contract[] = {
        "gcc", "-std=c99", "-Wno-unknown-pragmas", "-ffp-contract=fast",
        "-c", "a.c", "-o", "a.o"
    };
    const char *want_reassoc[] = {
        "gcc", "-std=c99", "-Wno-unknown-pragmas",
        "-ffp-contract=fast", "-fassociative-math",
        "-fno-signed-zeros", "-fno-trapping-math",
        "-c", "a.c", "-o", "a.o"
    };

    memset(&o, 0, sizeof o);
    tcfg_host(&cfg);
    m = test_map();
    d = diags_new(m);
    unsetenv("CRAFT_CFLAGS");
    unsetenv("CC");

    cc = mkcc(CC_GCC, "gcc", "gcc");
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                         FPM_CONTRACT, &inv, d));
    check_argv(&inv, want_contract,
               sizeof want_contract / sizeof want_contract[0]);
    cc_inv_free(&inv);

    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                         FPM_REASSOC, &inv, d));
    check_argv(&inv, want_reassoc,
               sizeof want_reassoc / sizeof want_reassoc[0]);
    cc_inv_free(&inv);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    diags_free(d);
    /* MSVC: contract adds no flags, reassoc is E410. */
    cc = mkcc(CC_MSVC, "cl.exe", "msvc");
    d = diags_new(m);
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                         FPM_CONTRACT, &inv, d));
    {
        const char *want_msvc[] = {
            "cl.exe", "-std=c99", "-Wno-unknown-pragmas", "-c", "a.c", "-o", "a.o"
        };

        check_argv(&inv, want_msvc, sizeof want_msvc / sizeof want_msvc[0]);
    }
    cc_inv_free(&inv);
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                          FPM_REASSOC, &inv, d));
    CHECK(inv.argv == NULL);
    CHECK_EQ_INT(inv.argc, 0);
    {
        char *s = render(d);

        CHECK(strstr(s, "E410") != NULL);
        CHECK(strstr(s, "reassoc") != NULL);
        free(s);
    }
    diags_free(d);

    /* Unknown family and an unknown mode are E410 too. */
    cc = mkcc(CC_UNKNOWN, "weirdcc", "weirdcc");
    d = diags_new(m);
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                          FPM_CONTRACT, &inv, d));
    {
        char *s = render(d);

        CHECK(strstr(s, "E410") != NULL);
        CHECK(strstr(s, "weirdcc") != NULL);
        free(s);
    }
    diags_free(d);
    d = diags_new(m);
    cc = mkcc(CC_GCC, "gcc", "gcc");
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                          99, &inv, d));
    {
        char *s = render(d);

        CHECK(strstr(s, "E410") != NULL);
        CHECK(strstr(s, "99") != NULL);
        free(s);
    }
    diags_free(d);

    target_free(&cfg);
    srcmap_free(m);
}

static void binding_includes(void) {
    char root[] = "/tmp/craft-ccinv-XXXXXX";
    char gcfile[2048], gcdir[1024], thr[1024], osd[1024], mathd[1024], rti[1024];
    Options o;
    TargetCfg cfg;
    Paths p;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    char *want[24];
    size_t nw = 0;

    CHECK(mkdtemp(root) != NULL);
    snprintf(rti, sizeof rti, "%s/rt-inc", root);
    snprintf(gcdir, sizeof gcdir, "%s/custom", root);
    snprintf(gcfile, sizeof gcfile, "%s/craft_gc_conf.h", gcdir);
    snprintf(thr, sizeof thr, "%s/runtime/thread/single", root);
    snprintf(osd, sizeof osd, "%s/runtime/os/posix", root);
    snprintf(mathd, sizeof mathd, "%s/runtime/math/stdc", root);
    CHECK(fs_mkdirs(rti) == 0);
    CHECK(fs_mkdirs(gcdir) == 0);
    CHECK(fs_mkdirs(thr) == 0);
    CHECK(fs_mkdirs(osd) == 0);
    CHECK(fs_mkdirs(mathd) == 0);
    {
        FILE *f = fopen(gcfile, "w");

        CHECK(f != NULL);
        if (f) {
            fputs("#define SC_GC 1\n", f);
            fclose(f);
        }
    }

    memset(&o, 0, sizeof o);
    memset(&p, 0, sizeof p);
    o.cc = "ccx";
    p.root = root;
    p.rt_include = rti;
    tcfg_host(&cfg);
    CHECK_EQ_INT(tcfg_set(&cfg, "os-binding", "posix"), 0);
    CHECK_EQ_INT(tcfg_set(&cfg, "thread-binding", "single"), 0);
    CHECK_EQ_INT(tcfg_set(&cfg, "math-binding", "stdc"), 0);
    CHECK_EQ_INT(tcfg_set(&cfg, "gc-binding", gcfile), 0);
    cc = mkcc(CC_GCC, "ccx", "gcc");
    m = test_map();
    d = diags_new(m);
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_compile(&o, &cfg, &cc, &p, "b.c", "b.o",
                         FPM_STRICT, &inv, d));
    want[nw++] = "ccx";
    want[nw++] = "-std=c99";
    want[nw++] = "-Wno-unknown-pragmas";
    want[nw++] = "-ffp-contract=off";
    want[nw++] = "-I"; want[nw++] = rti;
    want[nw++] = "-I"; want[nw++] = gcdir;
    want[nw++] = "-I"; want[nw++] = thr;
    want[nw++] = "-I"; want[nw++] = osd;
    want[nw++] = "-I"; want[nw++] = mathd;
    want[nw++] = "-c";
    want[nw++] = "b.c";
    want[nw++] = "-o";
    want[nw++] = "b.o";
    check_argv(&inv, (const char *const *)want, nw);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    cc_inv_free(&inv);
    target_free(&cfg);
    diags_free(d);
    srcmap_free(m);

    remove(gcfile);
    rmdir(gcdir);
    rmdir(rti);
    rmdir(thr);
    snprintf(gcdir, sizeof gcdir, "%s/runtime/thread", root);
    rmdir(gcdir);
    rmdir(osd);
    snprintf(gcdir, sizeof gcdir, "%s/runtime/os", root);
    rmdir(gcdir);
    rmdir(mathd);
    snprintf(gcdir, sizeof gcdir, "%s/runtime/math", root);
    rmdir(gcdir);
    snprintf(gcdir, sizeof gcdir, "%s/runtime", root);
    rmdir(gcdir);
    rmdir(root);
}

static void link_checks(void) {
    Options o;
    TargetCfg cfg;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    const char *inputs[] = { "a.o", NULL, "b.o" };
    const char *ld[] = { "-L/tmp/lib", "-lgc" };
    const char *want[] = {
        "clang", "-std=c99", "-Wno-unknown-pragmas", "-ffp-contract=off",
        "a.o", "b.o", "-lfoo", "libbar.a", "-L/tmp/lib", "-lgc",
        "-o", "prog"
    };

    memset(&o, 0, sizeof o);
    memset(&cfg, 0, sizeof cfg);
    tcfg_host(&cfg);
    CHECK_EQ_INT(tcfg_set(&cfg, "link", "-lfoo libbar.a"), 0);
    o.ld_flags = ld;
    o.nld_flags = 2;
    cc = mkcc(CC_CLANG, "clang", "clang");
    m = test_map();
    d = diags_new(m);
    unsetenv("CRAFT_CFLAGS");
    unsetenv("CC");
    memset(&inv, 0, sizeof inv);
    CHECK(cc_inv_link(&o, &cfg, &cc, NULL, inputs, 3, "prog", &inv, d));
    check_argv(&inv, want, sizeof want / sizeof want[0]);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    cc_inv_free(&inv);
    target_free(&cfg);
    diags_free(d);

    /* A refused target link argument is E409 naming the target file. */
    memset(&cfg, 0, sizeof cfg);
    tcfg_host(&cfg);
    CHECK_EQ_INT(tcfg_set(&cfg, "link", "/tmp/libx.a -ffast-math"), 0);
    o.ld_flags = NULL;
    o.nld_flags = 0;
    d = diags_new(m);
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_link(&o, &cfg, &cc, NULL, inputs, 3, "prog", &inv, d));
    CHECK(inv.argv == NULL);
    CHECK_EQ_INT(inv.argc, 0);
    {
        char *s = render(d);

        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        CHECK(strstr(s, "E409") != NULL);
        CHECK(strstr(s, "-ffast-math") != NULL);
        CHECK(strstr(s, "target link") != NULL);
        free(s);
    }
    diags_free(d);
    target_free(&cfg);

    /* A refused --ld-flag is E409 naming the option. */
    memset(&cfg, 0, sizeof cfg);
    tcfg_host(&cfg);
    {
        static const char *ldbad[] = { "-Ofast" };

        o.ld_flags = ldbad;
        o.nld_flags = 1;
    }
    d = diags_new(m);
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_link(&o, &cfg, &cc, NULL, inputs, 3, "prog", &inv, d));
    CHECK(inv.argv == NULL);
    CHECK_EQ_INT(inv.argc, 0);
    {
        char *s = render(d);

        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        CHECK(strstr(s, "E409") != NULL);
        CHECK(strstr(s, "-Ofast") != NULL);
        CHECK(strstr(s, "--ld-flag") != NULL);
        free(s);
    }
    diags_free(d);
    target_free(&cfg);

    srcmap_free(m);
}

static void refusals_and_args(void) {
    Options o;
    TargetCfg cfg;
    CcInfo cc;
    Diags *d;
    SrcMap *m;
    CcInv inv;
    const char *bad[] = { "-ffast-math" };

    memset(&o, 0, sizeof o);
    tcfg_host(&cfg);
    cc = mkcc(CC_GCC, "gcc", "gcc");
    m = test_map();
    d = diags_new(m);
    unsetenv("CRAFT_CFLAGS");
    unsetenv("CC");

    /* Refused --cc-flag via cc_inv_compile is E409 and writes no command. */
    o.cc_flags = (const char **)bad;
    o.ncc_flags = 1;
    memset(&inv, 0, sizeof inv);
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                          FPM_STRICT, &inv, d));
    CHECK(inv.argv == NULL);
    CHECK_EQ_INT(inv.argc, 0);
    {
        char *s = render(d);

        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        CHECK(strstr(s, "E409") != NULL);
        CHECK(strstr(s, "-ffast-math") != NULL);
        CHECK(strstr(s, "--cc-flag") != NULL);
        free(s);
    }
    diags_free(d);
    d = diags_new(m);

    /* Missing required arguments fail without touching output. */
    o.cc_flags = NULL;
    o.ncc_flags = 0;
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", "a.o",
                          FPM_STRICT, NULL, d));
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, NULL, "a.o",
                          FPM_STRICT, &inv, d));
    CHECK(!cc_inv_compile(&o, &cfg, &cc, NULL, "a.c", NULL,
                          FPM_STRICT, &inv, d));
    CHECK(!cc_inv_link(&o, &cfg, &cc, NULL, NULL, 0, NULL, &inv, d));
    cc_inv_free(NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    diags_free(d);
    target_free(&cfg);
    srcmap_free(m);
}

int main(void) {
    char *old_cc = getenv("CC") ? strdup(getenv("CC")) : NULL;
    char *old_cf = getenv("CRAFT_CFLAGS") ? strdup(getenv("CRAFT_CFLAGS")) : NULL;

    compile_basic();
    program_and_family();
    relaxed_modes();
    binding_includes();
    link_checks();
    refusals_and_args();
    if (old_cc) {
        setenv("CC", old_cc, 1);
        free(old_cc);
    } else {
        unsetenv("CC");
    }
    if (old_cf) {
        setenv("CRAFT_CFLAGS", old_cf, 1);
        free(old_cf);
    } else {
        unsetenv("CRAFT_CFLAGS");
    }
    TEST_MAIN_END()
}
