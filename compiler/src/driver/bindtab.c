#include "bindtab.h"

#include <string.h>

static const BindDesc k_binds[] = {
    {
        BK_THREAD, "posix",
        { "libsc_thread_posix.a", NULL, NULL },
        { "-lpthread", NULL },
        { "sc_gc_thread_register", "sc_gc_thread_unregister" },
        "runtime/thread/posix"
    },
    {
        BK_THREAD, "c11",
        { "libsc_thread_c11.a", NULL, NULL },
        { "-lpthread", NULL },
        { "sc_gc_thread_register", "sc_gc_thread_unregister" },
        "runtime/thread/c11"
    },
    {
        BK_GC, "boehm",
        { "libsc_gc_boehm.a", NULL, NULL },
        { "-lgc", NULL },
        { NULL, NULL },
        NULL
    },
    {
        BK_MATH, "core-math",
        { "libsc_math_core.a", "libsc_math_exact.a", NULL },
        { NULL, NULL },
        { NULL, NULL },
        NULL
    },
    {
        BK_MATH, "system",
        { "libsc_math_system.a", "libsc_math_exact.a", NULL },
        { "-lm", NULL },
        { NULL, NULL },
        NULL
    }
};

static const BindDesc k_none_stubs = {
    BK_OS, "none",
    { "libsc_os_none.a", NULL, NULL },
    { NULL, NULL },
    { NULL, NULL },
    NULL
};

const BindDesc *bindtab_find(BindKind k, const char *name) {
    size_t i;

    if (!name)
        return NULL;
    for (i = 0; i < sizeof k_binds / sizeof k_binds[0]; i++) {
        if (k_binds[i].kind == k && strcmp(k_binds[i].name, name) == 0)
            return &k_binds[i];
    }
    return NULL;
}

const BindDesc *bindtab_none_stubs(void) {
    return &k_none_stubs;
}
