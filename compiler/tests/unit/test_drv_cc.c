#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "driver/ccdrv.h"
#include "driver/options.h"
#include "sema/tcfg.h"
#include "sema/hir.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "base/codes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char *render(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

/* Fake compiler that ignores its probe arguments and dumps a canned macro set. */
static bool mkcc(char *path, size_t n, int flt) {
    const char *tmp = getenv("TMPDIR");
    int fd;
    FILE *f;

    if (!tmp || !*tmp)
        tmp = "/tmp";
    snprintf(path, n, "%s/craft-ccfake-XXXXXX", tmp);
    fd = mkstemp(path);
    if (fd < 0)
        return false;
    f = fdopen(fd, "w");
    if (!f) {
        close(fd);
        remove(path);
        return false;
    }
    fprintf(f, "#!/bin/sh\ncat <<'EOF'\n"
               "#define __GNUC__ 13\n"
               "#define __GNUC_MINOR__ 2\n"
               "#define __GNUC_PATCHLEVEL__ 0\n"
               "#define __FLT_EVAL_METHOD__ %d\n"
               "EOF\n", flt);
    if (fclose(f) != 0 || chmod(path, 0755) != 0) {
        remove(path);
        return false;
    }
    return true;
}

/* Fake compiler that refuses: exits 1 and explains itself on stderr. */
static bool mkcc_fail(char *path, size_t n) {
    const char *tmp = getenv("TMPDIR");
    int fd;
    FILE *f;

    if (!tmp || !*tmp)
        tmp = "/tmp";
    snprintf(path, n, "%s/craft-ccfail-XXXXXX", tmp);
    fd = mkstemp(path);
    if (fd < 0)
        return false;
    f = fdopen(fd, "w");
    if (!f) {
        close(fd);
        remove(path);
        return false;
    }
    fputs("#!/bin/sh\necho 'cc-fail: not for you' >&2\nexit 1\n", f);
    if (fclose(f) != 0 || chmod(path, 0755) != 0) {
        remove(path);
        return false;
    }
    return true;
}

static void probe_checks(SrcMap *m) {
    char path[512];

    /* __FLT_EVAL_METHOD__ 0: accepted, family identified. */
    if (mkcc(path, sizeof path, 0)) {
        Diags *d = diags_new(m);
        CcInfo c;
        bool ok = cc_probe(path, &c, d);

        CHECK(ok);
        CHECK_EQ_INT(c.fam, CC_GCC);
        CHECK_EQ_INT(c.flt_eval_method, 0);
        CHECK_EQ_STR(c.name, "gcc");
        CHECK_EQ_STR(c.version, "13.2.0");
        CHECK_EQ_STR(c.path, path);
        CHECK_EQ_INT(strlen(c.macro_hash), 64);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
        free(c.path);
        free(c.name);
        free(c.version);
        diags_free(d);
        remove(path);
    } else {
        CHECK(!"mkstemp fake compiler");
    }

    /* __FLT_EVAL_METHOD__ 2: refused with E409. */
    if (mkcc(path, sizeof path, 2)) {
        Diags *d = diags_new(m);
        CcInfo c;
        bool ok = cc_probe(path, &c, d);
        char *s = render(d);

        CHECK(!ok);
        CHECK_EQ_INT(c.flt_eval_method, 2);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        CHECK(strstr(s, "E409") != NULL);
        CHECK(strstr(s, path) != NULL);
        CHECK(strstr(s, "2") != NULL);
        free(s);
        /* A refused probe releases what it allocated: the caller reads false
           as "no C compiler" and never frees these (D-M1). */
        CHECK(c.path == NULL);
        CHECK(c.name == NULL);
        CHECK(c.version == NULL);
        free(c.path);
        free(c.name);
        free(c.version);
        diags_free(d);
        remove(path);
    } else {
        CHECK(!"mkstemp fake compiler");
    }

    /* A compiler that cannot be run at all: E410, nothing leaked. */
    if (mkcc_fail(path, sizeof path)) {
        Diags *d = diags_new(m);
        CcInfo c;
        bool ok = cc_probe(path, &c, d);
        char *s = render(d);

        CHECK(!ok);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        CHECK(strstr(s, "E410") != NULL);
        CHECK(strstr(s, "not for you") != NULL);
        free(s);
        CHECK(c.path == NULL);
        CHECK(c.name == NULL);
        CHECK(c.version == NULL);
        free(c.path);
        free(c.name);
        free(c.version);
        diags_free(d);
        remove(path);
    } else {
        CHECK(!"mkstemp fake compiler");
    }

    /* Real $CC: skipped when the variable is absent. */
    {
        const char *cc = getenv("CC");

        if (cc && *cc) {
            Diags *d = diags_new(m);
            CcInfo c;
            bool ok = cc_probe(cc, &c, d);

            CHECK(ok);
            CHECK_EQ_INT(c.flt_eval_method, 0);
            if (ok)
                CHECK(c.fam != CC_UNKNOWN);
            free(c.path);
            free(c.name);
            free(c.version);
            diags_free(d);
        }
    }
}

static void fp_checks(SrcMap *m) {
    CcInfo c = {0};
    const char *const *f;
    const char *const *fl;
    size_t n;
    size_t nn;

    c.fam = CC_GCC;
    f = cc_fp_flags(&c, &n);
    CHECK(f != NULL);
    CHECK_EQ_INT(n, 1);
    if (f)
        CHECK_EQ_STR(f[0], "-ffp-contract=off");

    c.fam = CC_CLANG;
    f = cc_fp_flags(&c, &n);
    CHECK(f != NULL);
    CHECK_EQ_INT(n, 1);
    if (f)
        CHECK_EQ_STR(f[0], "-ffp-contract=off");

    c.fam = CC_MSVC;
    f = cc_fp_flags(&c, &n);
    CHECK(f == NULL);
    CHECK_EQ_INT(n, 0);

    c.fam = CC_UNKNOWN;
    f = cc_fp_flags(&c, &n);
    CHECK(f == NULL);
    CHECK_EQ_INT(n, 0);

    f = cc_fp_flags(NULL, &n);
    CHECK(f == NULL);
    CHECK_EQ_INT(n, 0);

    c.fam = CC_GCC;
    c.name = (char *)"gcc";
    {
        Diags *d = diags_new(m);

        CHECK(cc_fp_relaxed(&c, FPM_STRICT, &fl, &nn, d));
        CHECK(fl == NULL);
        CHECK_EQ_INT(nn, 0);
        CHECK(cc_fp_relaxed(&c, FPM_CONTRACT, &fl, &nn, d));
        CHECK_EQ_INT(nn, 1);
        if (fl)
            CHECK_EQ_STR(fl[0], "-ffp-contract=fast");
        CHECK(cc_fp_relaxed(&c, FPM_REASSOC, &fl, &nn, d));
        CHECK_EQ_INT(nn, 4);
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
        diags_free(d);
    }
    {
        Diags *d = diags_new(m);

        c.fam = CC_MSVC;
        c.name = (char *)"msvc";
        CHECK(cc_fp_relaxed(&c, FPM_CONTRACT, &fl, &nn, d));
        CHECK_EQ_INT(nn, 0);
        CHECK(!cc_fp_relaxed(&c, FPM_REASSOC, &fl, &nn, d));
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
        diags_free(d);
    }
}

static const char *const bad[] = {
    "-ffast-math", "-Ofast", "-funsafe-math-optimizations",
    "-ffinite-math-only", "-fassociative-math", "/fp:fast"
};
static const char *const labels[] = { "--cc-flag", "CRAFT_CFLAGS", "target cflags" };

static void refused_checks(SrcMap *m) {
    for (size_t src = 0; src < 3; src++) {
        for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
            Options o = {0};
            TargetCfg t = {0};
            Diags *d = diags_new(m);
            char **v = NULL;
            size_t n = 0;
            char *s;

            if (src == 0) {
                o.cc_flags = (const char **)&bad[i];
                o.ncc_flags = 1;
            } else if (src == 1) {
                setenv("CRAFT_CFLAGS", bad[i], 1);
            } else {
                t.cflags = (char **)&bad[i];
                t.ncflags = 1;
            }

            CHECK(!cc_options(&t, &o, &v, &n, d));
            CHECK(v == NULL);
            CHECK_EQ_INT(n, 0);
            CHECK_EQ_INT(diags_count(d, SEV_ERROR), 1);
            s = render(d);
            CHECK(strstr(s, "E409") != NULL);
            CHECK(strstr(s, bad[i]) != NULL);
            CHECK(strstr(s, labels[src]) != NULL);
            free(s);

            if (src == 1)
                unsetenv("CRAFT_CFLAGS");
            diags_free(d);
        }
    }

    /* Accepted options from all three sources keep their order. */
    {
        Options o = {0};
        TargetCfg t = {0};
        const char *cf[] = { "-O2" };
        const char *tf[] = { "-std=c11" };
        Diags *d = diags_new(m);
        char **v = NULL;
        size_t n = 0;

        o.cc_flags = cf;
        o.ncc_flags = 1;
        setenv("CRAFT_CFLAGS", "-g -Wall", 1);
        t.cflags = (char **)tf;
        t.ncflags = 1;

        CHECK(cc_options(&t, &o, &v, &n, d));
        CHECK_EQ_INT(n, 4);
        if (v && n == 4) {
            CHECK_EQ_STR(v[0], "-O2");
            CHECK_EQ_STR(v[1], "-g");
            CHECK_EQ_STR(v[2], "-Wall");
            CHECK_EQ_STR(v[3], "-std=c11");
        }
        for (size_t i = 0; i < n; i++)
            free(v[i]);
        free(v);
        unsetenv("CRAFT_CFLAGS");
        CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
        diags_free(d);
    }
}

static void run_checks(void) {
    char *a1[] = { "sh", "-c", "exit 3", NULL };
    char *a2[] = { "sh", "-c", "kill -TERM $$", NULL };
    char *a3[] = { "craft-no-such-cc-xyz", NULL };
    CcRun r = {0};

    CHECK_EQ_INT(cc_run(a1, &r), 3);
    CHECK_EQ_INT(r.status, 3);
    CHECK_EQ_STR(r.out, "");
    free(r.out);
    free(r.err);

    memset(&r, 0, sizeof r);
    CHECK_EQ_INT(cc_run(a2, &r), 128 + 15);
    CHECK_EQ_INT(r.status, 128 + 15);
    free(r.out);
    free(r.err);

    memset(&r, 0, sizeof r);
    CHECK_EQ_INT(cc_run(a3, &r), -1);
    CHECK_EQ_INT(r.status, -1);
    free(r.out);
    free(r.err);
}

int main(void) {
    SrcMap *m = srcmap_new();

    srcmap_add(m, "drv.craft", "", 0);
    probe_checks(m);
    fp_checks(m);
    refused_checks(m);
    run_checks();
    srcmap_free(m);

    TEST_MAIN_END()
}
