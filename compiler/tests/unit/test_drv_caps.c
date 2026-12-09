#include "harness.h"

#include <stdlib.h>
#include "driver/target.h"
#include "sema/tcfg.h"

static const char *const os_caps[] = {
    "HAS_ARGS", "HAS_ENV_READ", "HAS_ENV", "HAS_CWD",
    "HAS_SIGNALS", "HAS_SIGNALS_POSIX", "HAS_ENTROPY", "HAS_FS_STDC",
    "HAS_FS", "HAS_SYMLINK", "HAS_PROCESS", "HAS_SHELL",
    "HAS_CLOCK_MONO", "HAS_CLOCK_WALL", "HAS_LOCAL_TZ", "HAS_NET",
};

static const char *const th_caps[] = {
    "HAS_THREADS", "HAS_CLOCK", "HAS_LOCK_FREE_ATOMIC64",
};

static const char *const c_caps[] = {
    "HAS_C_SETJMP", "HAS_C_STDIO", "HAS_C_STDLIB", "HAS_C_TIME", "HAS_C_MEM",
};

static const bool posix_os[] = {
    true, true, true, true, true, true, true, false,
    true, true, true, true, true, true, true, true,
};

static const bool stdc_os[] = {
    true, true, false, false, true, false, false, true,
    false, false, false, true, false, true, false, false,
};

static const bool none_os[] = {
    false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false,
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

int main(void) {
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
