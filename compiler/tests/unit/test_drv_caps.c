#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "driver/paths.h"
#include "driver/target.h"
#include "sema/fsutil.h"
#include "sema/tcfg.h"

static const char *const os_caps[] = {
    "HAS_ARGS", "HAS_ENV_READ", "HAS_ENV", "HAS_CWD",
    "HAS_SIGNALS", "HAS_SIGNALS_POSIX", "HAS_ENTROPY", "HAS_FS_STDC",
    "HAS_FS", "HAS_SYMLINK", "HAS_PROCESS", "HAS_SHELL",
    "HAS_CLOCK_MONO", "HAS_CLOCK_WALL", "HAS_LOCAL_TZ", "HAS_NET", "HAS_TERM",
};

static const char *const th_caps[] = {
    "HAS_THREADS", "HAS_CLOCK", "HAS_LOCK_FREE_ATOMIC64",
};

static const char *const c_caps[] = {
    "HAS_C_SETJMP", "HAS_C_STDIO", "HAS_C_STDLIB", "HAS_C_TIME", "HAS_C_MEM",
};

static const bool posix_os[] = {
    true, true, true, true, true, true, true, false,
    true, true, true, true, true, true, true, true, true,
};

static const bool stdc_os[] = {
    true, true, false, false, true, false, false, true,
    false, false, false, true, false, true, false, false, false,
};

static const bool none_os[] = {
    false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false, false,
};

static const bool posix_th[] = { true, true, true };
static const bool single_th[] = { false, true, true };
static const bool none_th[] = { false, false, false };
static const bool c_all_true[] = { true, true, true, true, true };

#define NELEM(a) (sizeof (a) / sizeof (a)[0])

static void set_ok(TargetCfg *c, const char *key, const char *val) {
    CHECK_EQ_INT(tcfg_set(c, key, val), 0);
}

static void check_caps(const TargetCfg *c, const char *const *names,
                       const bool *want, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        TargetConst tc;
        bool cap = target_cap(c, names[i]);

        CHECK_EQ_INT(cap, want[i]);
        CHECK(target_const(c, names[i], &tc));
        CHECK_EQ_INT(tc.kind, TC_BOOL);
        CHECK_EQ_INT(tc.v.b, cap);
    }
}

static void check_os(const TargetCfg *c, const bool *want) {
    check_caps(c, os_caps, want, NELEM(os_caps));
}

static void check_th(const TargetCfg *c, const bool *want) {
    check_caps(c, th_caps, want, NELEM(th_caps));
}

static void check_c(const TargetCfg *c) {
    check_caps(c, c_caps, c_all_true, NELEM(c_caps));
}

static bool gc_cap(const TargetCfg *c) {
    const char *name = "HAS_GC";
    TargetConst tc;

    CHECK(target_const(c, name, &tc));
    CHECK_EQ_INT(tc.kind, TC_BOOL);
    CHECK_EQ_INT(tc.v.b, target_cap(c, name));
    return target_cap(c, name);
}

static void ref_posix(TargetCfg *c) {
    tcfg_host(c);
    set_ok(c, "os-binding", "posix");
    set_ok(c, "thread-binding", "posix");
    set_ok(c, "gc-binding", "posix");
}

static void ref_stdc(TargetCfg *c) {
    tcfg_host(c);
    set_ok(c, "os-binding", "stdc");
    set_ok(c, "thread-binding", "single");
    set_ok(c, "gc-binding", "0");
}

static void ref_none(TargetCfg *c) {
    tcfg_host(c);
    set_ok(c, "os-binding", "none");
    set_ok(c, "thread-binding", "none");
    set_ok(c, "gc-binding", "0");
}

static void ref_single(TargetCfg *c) {
    tcfg_host(c);
    set_ok(c, "os-binding", "none");
    set_ok(c, "thread-binding", "single");
    set_ok(c, "gc-binding", "0");
}

/* A PATH binding is read from its header through the C preprocessor, so a
 * capability's value arrives as the C compiler writes it.  `0x1` is one:
 * parsing the text base 10 stopped at the `x` and reported the capability
 * off (D-M7).  The reference values are what `cc -dM -E -x c craft_os.h`
 * reports for this header. */
static void path_binding_caps(void) {
    const char *tmp = getenv("TMPDIR");
    char tmpl[512];
    char *bind, *hdr;
    FILE *f;
    TargetCfg c;

    if (!tmp || !*tmp)
        tmp = "/tmp";
    snprintf(tmpl, sizeof tmpl, "%s/craft-caps-XXXXXX", tmp);
    if (!mkdtemp(tmpl)) {
        CHECK(!"mkdtemp");
        return;
    }
    bind = fs_join(tmpl, "bindings");
    if (fs_mkdirs(bind) != 0) {
        CHECK(!"mkdirs");
        free(bind);
        return;
    }
    hdr = fs_join(bind, "craft_os.h");
    f = fopen(hdr, "w");
    CHECK(f != NULL);
    if (f) {
        fputs("#define SC_HAS_ARGS 1\n"
              "#define SC_HAS_ENV_READ 1\n"
              "#define SC_HAS_ENV 0\n"
              "#define SC_HAS_CWD 0x1\n"
              "#define SC_HAS_SIGNALS 1\n"
              "#define SC_HAS_SIGNALS_POSIX 0\n"
              "#define SC_HAS_ENTROPY 0x0\n"
              "#define SC_HAS_FS_STDC 0\n"
              "#define SC_HAS_FS 1L\n"
              "#define SC_HAS_SYMLINK 0\n"
              "#define SC_HAS_PROCESS 1\n"
              "#define SC_HAS_SHELL 0\n"
              "#define SC_HAS_CLOCK_MONO 0\n"
              "#define SC_HAS_CLOCK_WALL 1\n"
              "#define SC_HAS_LOCAL_TZ 0\n"
              "#define SC_HAS_NET 1U\n"
              "#define SC_HAS_TERM 1U\n", f);
        fclose(f);

        tcfg_host(&c);
        CHECK_EQ_INT(tcfg_set(&c, "os-binding", bind), 0);
        CHECK_EQ_INT(tcfg_set(&c, "thread-binding", "none"), 0);
        CHECK_EQ_INT(tcfg_set(&c, "gc-binding", "0"), 0);
        /* "0x1" */
        CHECK(target_cap(&c, "HAS_CWD"));
        /* "0x0" */
        CHECK(!target_cap(&c, "HAS_ENTROPY"));
        /* "1L" and "1U" */
        CHECK(target_cap(&c, "HAS_FS"));
        CHECK(target_cap(&c, "HAS_NET"));
        CHECK(target_cap(&c, "HAS_TERM"));
        /* an expression this cannot evaluate: present, so on */
        CHECK(target_cap(&c, "HAS_ARGS"));
        /* "0" */
        CHECK(!target_cap(&c, "HAS_SHELL"));
        target_free(&c);
    }
    unlink(hdr);
    rmdir(bind);
    rmdir(tmpl);
    free(hdr);
    free(bind);
}

int main(void) {
    path_binding_caps();

    {
        TargetCfg c;

        ref_posix(&c);
        check_os(&c, posix_os);
        check_th(&c, posix_th);
        check_c(&c);
        CHECK(gc_cap(&c));
        target_free(&c);
    }
    {
        TargetCfg c;

        ref_stdc(&c);
        check_os(&c, stdc_os);
        check_th(&c, single_th);
        check_c(&c);
        CHECK(!gc_cap(&c));
        target_free(&c);
    }
    {
        TargetCfg c;

        ref_none(&c);
        check_os(&c, none_os);
        check_th(&c, none_th);
        check_c(&c);
        CHECK(!gc_cap(&c));
        target_free(&c);
    }
    {
        TargetCfg c;

        ref_single(&c);
        check_os(&c, none_os);
        check_th(&c, single_th);
        check_c(&c);
        CHECK(!gc_cap(&c));
        target_free(&c);
    }
    {
        TargetCfg c;
        TargetConst tc;

        ref_posix(&c);
        c.hosted = false;
        check_os(&c, none_os);
        check_th(&c, posix_th);
        CHECK(!target_cap(&c, "HOSTED"));
        CHECK(target_const(&c, "HOSTED", &tc));
        CHECK(!tc.v.b);
        target_free(&c);
    }
    {
        TargetCfg c;
        TargetConst tc;

        tcfg_host(&c);
        c.c_setjmp = false;
        c.c_stdlib = false;
        CHECK(!target_cap(&c, "HAS_C_SETJMP"));
        CHECK(!target_cap(&c, "HAS_C_STDLIB"));
        CHECK(target_const(&c, "HAS_C_SETJMP", &tc));
        CHECK(!tc.v.b);
        target_free(&c);
    }
    {
        TargetCfg c;
        TargetConst tc;

        tcfg_host(&c);
        CHECK(!target_cap(&c, "HAS_UNKNOWN"));
        CHECK(!target_const(&c, "HAS_UNKNOWN", &tc));
        CHECK(!target_const(&c, "NOPE", &tc));
        target_free(&c);
    }
    {
        TargetCfg c;
        TargetConst tc;

        tcfg_host(&c);
        CHECK(target_const(&c, "MATH_BINDING_SYSTEM", &tc) && tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_CORE_MATH", &tc) && !tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_NONE", &tc) && !tc.v.b);
        set_ok(&c, "math-binding", "core-math");
        CHECK(target_const(&c, "MATH_BINDING_SYSTEM", &tc) && !tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_CORE_MATH", &tc) && tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_NONE", &tc) && !tc.v.b);
        set_ok(&c, "math-binding", "none");
        CHECK(target_const(&c, "MATH_BINDING_SYSTEM", &tc) && !tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_CORE_MATH", &tc) && !tc.v.b);
        CHECK(target_const(&c, "MATH_BINDING_NONE", &tc) && tc.v.b);
        target_free(&c);
    }
    {
        TargetCfg c;

        /* a built-in "none" name must switch HAS_GC off, like BIND_NONE (a41 finding) */
        tcfg_host(&c);
        set_ok(&c, "gc-binding", "none");
        CHECK(!gc_cap(&c));
        free(c.binding_path[0]);

        tcfg_host(&c);
        set_ok(&c, "gc-binding", "posix");
        CHECK(gc_cap(&c));
        free(c.binding_path[0]);
    }

    TEST_MAIN_END();
}
