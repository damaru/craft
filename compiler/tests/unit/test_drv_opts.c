#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/options.h"
#include "driver/target.h"
#include "sema/tcfg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* M6's CLI surface: every option row added for M6 parses into its field,
   the repeatable rows keep order, invalid values are usage errors, and
   CRAFT_CFLAGS reaches the C compiler option list.  Refused IEEE options
   are E409 through the same parsed Options. */

static FILE *errsink(void) {
    static FILE *f;

    if (!f)
        f = tmpfile();
    return f;
}

static int parse(Options *o, int n, const char *const *args) {
    char *argv[24];
    int i;

    options_free(o);
    argv[0] = (char *)"craft";
    for (i = 0; i < n && i < 22; i++)
        argv[i + 1] = (char *)args[i];
    argv[n + 1] = NULL;
    return options_parse(o, n + 1, argv, errsink());
}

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

static void option_rows(void) {
    Options o = { 0 };

    {
        const char *a[] = { "--target", "lin.craft", "--cc", "gcc-13" };
        CHECK_EQ_INT(parse(&o, 4, a), 0);
        CHECK_EQ_STR(o.target, "lin.craft");
        CHECK_EQ_STR(o.cc, "gcc-13");
    }
    {
        const char *a[] = { "--target=arm32-none", "--cc=clang" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK_EQ_STR(o.target, "arm32-none");
        CHECK_EQ_STR(o.cc, "clang");
    }
    {
        const char *a[] = {
            "--cc-flag", "-O2", "--cc-flag=-g",
            "--ld-flag", "-L/lib", "--ld-flag=-lm"
        };
        CHECK_EQ_INT(parse(&o, 6, a), 0);
        CHECK_EQ_INT(o.ncc_flags, 2);
        CHECK_EQ_STR(o.cc_flags[0], "-O2");
        CHECK_EQ_STR(o.cc_flags[1], "-g");
        CHECK_EQ_INT(o.nld_flags, 2);
        CHECK_EQ_STR(o.ld_flags[0], "-L/lib");
        CHECK_EQ_STR(o.ld_flags[1], "-lm");
    }
    {
        const char *a[] = {
            "--gc-binding", "g1", "--thread-binding", "t1",
            "--os-binding", "o1", "--math-binding", "m1"
        };
        CHECK_EQ_INT(parse(&o, 8, a), 0);
        CHECK_EQ_STR(o.gc_binding, "g1");
        CHECK_EQ_STR(o.thread_binding, "t1");
        CHECK_EQ_STR(o.os_binding, "o1");
        CHECK_EQ_STR(o.math_binding, "m1");
    }
    {
        const char *a[] = { "--emit", "c", "--emit-c", "--emit-only" };
        CHECK_EQ_INT(parse(&o, 4, a), 0);
        CHECK_EQ_STR(o.emit_name, "c");
        CHECK(o.emit_c);
        CHECK(o.emit_only);
    }
    {
        const char *a[] = { "--release", "--freestanding", "--strict-c" };
        CHECK_EQ_INT(parse(&o, 3, a), 0);
        CHECK(o.release);
        CHECK(o.freestanding);
        CHECK(o.strict_c);
    }
    {
        const char *a[] = { "--restrict=off", "--simd=vector_size" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK_EQ_STR(o.restrict_mode, "off");
        CHECK_EQ_STR(o.simd_mode, "vector_size");
    }
    {
        const char *a[] = { "--restrict", "on", "--simd", "portable" };
        CHECK_EQ_INT(parse(&o, 4, a), 0);
        CHECK_EQ_STR(o.restrict_mode, "on");
        CHECK_EQ_STR(o.simd_mode, "portable");
    }
    {
        const char *a[] = { "-o", "prog", "--out-dir", "gen", "--rt-lib", "rt" };
        CHECK_EQ_INT(parse(&o, 6, a), 0);
        CHECK_EQ_STR(o.out, "prog");
        CHECK_EQ_STR(o.out_dir, "gen");
        CHECK_EQ_STR(o.build_dir, "gen");
        CHECK_EQ_STR(o.rt_lib, "rt");
    }
    {
        const char *a[] = { "--out-dir=gen", "--build-dir=gen" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK_EQ_STR(o.out_dir, "gen");
        CHECK_EQ_STR(o.build_dir, "gen");
    }
    {
        const char *a[] = { "--build-dir", "only-build" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK_EQ_STR(o.build_dir, "only-build");
        CHECK(o.out_dir == NULL);
    }
    {
        const char *a[] = {
            "--link", "--no-link", "--no-line-directives",
            "--f-disable-boundscheck", "--keep-c"
        };
        CHECK_EQ_INT(parse(&o, 5, a), 0);
        CHECK(o.link);
        CHECK(o.no_link);
        CHECK(o.no_line_directives);
        CHECK(o.f_disable_boundscheck);
        CHECK(o.keep_c);
    }
    {
        const char *a[] = { "--report", "main.craft" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK(o.report);
        CHECK(o.report_file == NULL);
        CHECK_EQ_INT(o.nfiles, 1);
        CHECK_EQ_STR(o.files[0], "main.craft");
    }
    {
        const char *a[] = { "--report=build.txt" };
        CHECK_EQ_INT(parse(&o, 1, a), 0);
        CHECK(o.report);
        CHECK_EQ_STR(o.report_file, "build.txt");
        CHECK_EQ_INT(o.nfiles, 0);
    }
    {
        const char *a[] = { "--run", "-v" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK(o.run);
        CHECK(o.verbose);
    }
    {
        const char *a[] = { "--verbose" };
        CHECK_EQ_INT(parse(&o, 1, a), 0);
        CHECK(o.verbose);
    }
    {
        const char *a[] = { "--demangle" };
        CHECK_EQ_INT(parse(&o, 1, a), 0);
        CHECK(o.demangle);
        CHECK_EQ_STR(o.cmd, "demangle");
    }
    {
        const char *a[] = { "compile", "--demangle" };
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        CHECK(o.demangle);
        CHECK_EQ_STR(o.cmd, "compile");
    }

    options_free(&o);
}

static void option_errors(void) {
    Options o = { 0 };

    {
        const char *a[] = { "--restrict=maybe" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--simd=wide" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--out-dir", "one", "--build-dir", "two" };
        CHECK_EQ_INT(parse(&o, 4, a), 2);
        CHECK_EQ_STR(o.out_dir, "one");
        CHECK_EQ_STR(o.build_dir, "two");
    }
    {
        const char *a[] = { "--target" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--cc-flag" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--out-dir" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--restrict" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--emit-c=true" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    {
        const char *a[] = { "--no-such-m6-flag" };
        CHECK_EQ_INT(parse(&o, 1, a), 2);
    }
    options_free(&o);
}

static void check_cc_options_values(void) {
    const char *bad[] = {
        "-ffast-math", "-Ofast", "-funsafe-math-optimizations",
        "-ffinite-math-only", "-fassociative-math", "/fp:fast"
    };
    size_t i;

    /* CRAFT_CFLAGS is split on whitespace and follows --cc-flag. */
    {
        Options o = { 0 };
        TargetCfg t;
        SrcMap *m = test_map();
        Diags *d = diags_new(m);
        const char *a[] = { "--cc-flag", "-O2" };
        char **v = NULL;
        size_t n = 0;

        setenv("CRAFT_CFLAGS", "-g\t-DFOO=1  -Wall", 1);
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        tcfg_host(&t);
        CHECK(cc_options(&t, &o, &v, &n, d));
        CHECK_EQ_INT(n, 4);
        if (v && n == 4) {
            CHECK_EQ_STR(v[0], "-O2");
            CHECK_EQ_STR(v[1], "-g");
            CHECK_EQ_STR(v[2], "-DFOO=1");
            CHECK_EQ_STR(v[3], "-Wall");
        }
        for (i = 0; i < n; i++)
            free(v[i]);
        free(v);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
        target_free(&t);
        diags_free(d);
        srcmap_free(m);
        options_free(&o);
        unsetenv("CRAFT_CFLAGS");
    }

    /* --release defaults the C compile to -O2; an explicit -O wins because
       it follows on the command line. */
    {
        Options o = { 0 };
        TargetCfg t;
        SrcMap *m = test_map();
        Diags *d = diags_new(m);
        const char *a[] = { "--release" };
        char **v = NULL;
        size_t n = 0;

        CHECK_EQ_INT(parse(&o, 1, a), 0);
        tcfg_host(&t);
        CHECK(cc_options(&t, &o, &v, &n, d));
        CHECK_EQ_INT(n, 1);
        if (v && n == 1)
            CHECK_EQ_STR(v[0], "-O2");
        for (i = 0; i < n; i++)
            free(v[i]);
        free(v);
        target_free(&t);
        diags_free(d);
        srcmap_free(m);
        options_free(&o);
    }
    {
        Options o = { 0 };
        TargetCfg t;
        SrcMap *m = test_map();
        Diags *d = diags_new(m);
        const char *a[] = { "--release", "--cc-flag=-O3", "--cc-flag=-g" };
        char **v = NULL;
        size_t n = 0;

        CHECK_EQ_INT(parse(&o, 3, a), 0);
        tcfg_host(&t);
        CHECK(cc_options(&t, &o, &v, &n, d));
        CHECK_EQ_INT(n, 3);
        if (v && n == 3) {
            CHECK_EQ_STR(v[0], "-O2");
            CHECK_EQ_STR(v[1], "-O3");
            CHECK_EQ_STR(v[2], "-g");
        }
        for (i = 0; i < n; i++)
            free(v[i]);
        free(v);
        target_free(&t);
        diags_free(d);
        srcmap_free(m);
        options_free(&o);
    }

    /* All three sources in order: --cc-flag, CRAFT_CFLAGS, target cflags. */
    {
        Options o = { 0 };
        TargetCfg t;
        SrcMap *m = test_map();
        Diags *d = diags_new(m);
        const char *a[] = { "--cc-flag=-O1", "--cc-flag=-g" };
        char **v = NULL;
        size_t n = 0;

        setenv("CRAFT_CFLAGS", "-DENV", 1);
        CHECK_EQ_INT(parse(&o, 2, a), 0);
        tcfg_host(&t);
        CHECK_EQ_INT(tcfg_set(&t, "cflags", "-fno-strict-aliasing -g1"), 0);
        CHECK(cc_options(&t, &o, &v, &n, d));
        CHECK_EQ_INT(n, 5);
        if (v && n == 5) {
            CHECK_EQ_STR(v[0], "-O1");
            CHECK_EQ_STR(v[1], "-g");
            CHECK_EQ_STR(v[2], "-DENV");
            CHECK_EQ_STR(v[3], "-fno-strict-aliasing");
            CHECK_EQ_STR(v[4], "-g1");
        }
        for (i = 0; i < n; i++)
            free(v[i]);
        free(v);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
        target_free(&t);
        diags_free(d);
        srcmap_free(m);
        options_free(&o);
        unsetenv("CRAFT_CFLAGS");
    }

    /* Every refused option from --cc-flag, CRAFT_CFLAGS and target cflags is
       E409 and names its source. */
    for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        {
            Options o = { 0 };
            TargetCfg t;
            SrcMap *m = test_map();
            Diags *d = diags_new(m);
            const char *a[] = { "--cc-flag", bad[i] };
            char **v = NULL;
            size_t n = 0;
            char *s;

            CHECK_EQ_INT(parse(&o, 2, a), 0);
            tcfg_host(&t);
            CHECK(!cc_options(&t, &o, &v, &n, d));
            CHECK(v == NULL);
            CHECK_EQ_INT(n, 0);
            CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
            s = render(d);
            CHECK(strstr(s, "E409") != NULL);
            CHECK(strstr(s, bad[i]) != NULL);
            CHECK(strstr(s, "--cc-flag") != NULL);
            free(s);
            target_free(&t);
            diags_free(d);
            srcmap_free(m);
            options_free(&o);
        }
        {
            Options o = { 0 };
            TargetCfg t;
            SrcMap *m = test_map();
            Diags *d = diags_new(m);
            char **v = NULL;
            size_t n = 0;
            char *s;

            setenv("CRAFT_CFLAGS", bad[i], 1);
            CHECK_EQ_INT(parse(&o, 0, NULL), 0);
            tcfg_host(&t);
            CHECK(!cc_options(&t, &o, &v, &n, d));
            CHECK(v == NULL);
            CHECK_EQ_INT(n, 0);
            CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
            s = render(d);
            CHECK(strstr(s, "E409") != NULL);
            CHECK(strstr(s, bad[i]) != NULL);
            CHECK(strstr(s, "CRAFT_CFLAGS") != NULL);
            free(s);
            target_free(&t);
            diags_free(d);
            srcmap_free(m);
            options_free(&o);
            unsetenv("CRAFT_CFLAGS");
        }
        {
            Options o = { 0 };
            TargetCfg t;
            SrcMap *m = test_map();
            Diags *d = diags_new(m);
            char **v = NULL;
            size_t n = 0;
            char *s;

            CHECK_EQ_INT(parse(&o, 0, NULL), 0);
            tcfg_host(&t);
            CHECK_EQ_INT(tcfg_set(&t, "cflags", bad[i]), 0);
            CHECK(!cc_options(&t, &o, &v, &n, d));
            CHECK(v == NULL);
            CHECK_EQ_INT(n, 0);
            CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
            s = render(d);
            CHECK(strstr(s, "E409") != NULL);
            CHECK(strstr(s, bad[i]) != NULL);
            CHECK(strstr(s, "target cflags") != NULL);
            free(s);
            target_free(&t);
            diags_free(d);
            srcmap_free(m);
            options_free(&o);
        }
    }
}

int main(void) {
    char *old_cf = getenv("CRAFT_CFLAGS") ? strdup(getenv("CRAFT_CFLAGS")) : NULL;

    unsetenv("CRAFT_CFLAGS");
    option_rows();
    option_errors();
    check_cc_options_values();
    if (old_cf) {
        setenv("CRAFT_CFLAGS", old_cf, 1);
        free(old_cf);
    }
    TEST_MAIN_END()
}
