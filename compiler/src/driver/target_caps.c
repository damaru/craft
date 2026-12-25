/* Target capabilities and std/target constants. Reference bindings carry
 * fixed tables; a PATH binding is read from its header through the C
 * preprocessor (`cc -dM -E`). */

#define _POSIX_C_SOURCE 200809L

#include "driver/target.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum {
    CAP_ARGS, CAP_ENV_READ, CAP_ENV, CAP_CWD, CAP_SIGNALS, CAP_SIGNALS_POSIX,
    CAP_ENTROPY, CAP_FS_STDC, CAP_FS, CAP_SYMLINK, CAP_PROCESS, CAP_SHELL,
    CAP_CLOCK_MONO, CAP_CLOCK_WALL, CAP_LOCAL_TZ, CAP_NET, CAP_TERM, CAP_OS_COUNT
};

typedef struct { const char *name; bool on; } OsCap;

static const OsCap os_posix[CAP_OS_COUNT] = {
    { "HAS_ARGS", true }, { "HAS_ENV_READ", true }, { "HAS_ENV", true },
    { "HAS_CWD", true }, { "HAS_SIGNALS", true }, { "HAS_SIGNALS_POSIX", true },
    { "HAS_ENTROPY", true }, { "HAS_FS_STDC", false }, { "HAS_FS", true },
    { "HAS_SYMLINK", true }, { "HAS_PROCESS", true }, { "HAS_SHELL", true },
    { "HAS_CLOCK_MONO", true }, { "HAS_CLOCK_WALL", true },
    { "HAS_LOCAL_TZ", true }, { "HAS_NET", true }, { "HAS_TERM", true },
};

static const OsCap os_stdc[CAP_OS_COUNT] = {
    { "HAS_ARGS", true }, { "HAS_ENV_READ", true }, { "HAS_ENV", false },
    { "HAS_CWD", false }, { "HAS_SIGNALS", true }, { "HAS_SIGNALS_POSIX", false },
    { "HAS_ENTROPY", false }, { "HAS_FS_STDC", true }, { "HAS_FS", false },
    { "HAS_SYMLINK", false }, { "HAS_PROCESS", false }, { "HAS_SHELL", true },
    { "HAS_CLOCK_MONO", false }, { "HAS_CLOCK_WALL", true },
    { "HAS_LOCAL_TZ", false }, { "HAS_NET", false }, { "HAS_TERM", false },
};

static const char *const os_macros[CAP_OS_COUNT] = {
    "SC_HAS_ARGS", "SC_HAS_ENV_READ", "SC_HAS_ENV", "SC_HAS_CWD",
    "SC_HAS_SIGNALS", "SC_HAS_SIGNALS_POSIX", "SC_HAS_ENTROPY",
    "SC_HAS_FS_STDC", "SC_HAS_FS", "SC_HAS_SYMLINK", "SC_HAS_PROCESS",
    "SC_HAS_SHELL", "SC_HAS_CLOCK_MONO", "SC_HAS_CLOCK_WALL",
    "SC_HAS_LOCAL_TZ", "SC_HAS_NET", "SC_HAS_TERM",
};

static bool is_none(const char *name) {
    return !name || strcmp(name, "none") == 0;
}

static bool is_file(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 && !S_ISDIR(st.st_mode);
}

static char *xjoin(const char *dir, const char *base) {
    size_t a = strlen(dir), b = strlen(base);
    char *p = xmalloc(a + b + 2);

    memcpy(p, dir, a);
    p[a] = '/';
    memcpy(p + a + 1, base, b + 1);
    return p;
}

static char *xdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static char *binding_header(const char *path, const char *conf, const char *main) {
    char *p;

    if (is_file(path))
        return xdup(path);
    p = xjoin(path, conf);
    if (is_file(p))
        return p;
    free(p);
    return xjoin(path, main);
}

static char *dirname_of(const char *path) {
    const char *slash = strrchr(path, '/');
    size_t n;
    char *d;

    if (!slash)
        return xdup(".");
    n = (size_t)(slash - path);
    /* "/craft_os.h" is in the root directory, not in "": the empty string
       became the include argument "-I", which the C compiler then reads as
       "the next word is my directory" and the probe could not run (D-proof). */
    if (n == 0)
        return xdup("/");
    d = xmalloc(n + 1);
    memcpy(d, path, n);
    d[n] = '\0';
    return d;
}

static const char *macro_val(const char *out, const char *name, size_t *len) {
    size_t nl = strlen(name);
    const char *p = out;

    *len = 0;
    while (p && *p) {
        const char *e = strchr(p, '\n');
        size_t ln = e ? (size_t)(e - p) : strlen(p);
        size_t off = 8 + nl;

        if (ln >= off && memcmp(p, "#define ", 8) == 0 &&
            memcmp(p + 8, name, nl) == 0 &&
            (ln == off || p[off] == ' ' || p[off] == '\t')) {
            const char *v = p + off, *end = p + ln;

            while (v < end && (*v == ' ' || *v == '\t'))
                v++;
            while (end > v && (end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t'))
                end--;
            *len = (size_t)(end - v);
            return v;
        }
        p = e ? e + 1 : NULL;
    }
    return NULL;
}

/* A capability macro's value. The dump is the C compiler's own text, so a
   value may be written the way C writes it: `0x1` is one, `1L` and `1U` are
   one, `0` is off. Parsing base 10 made `0x1` stop at the `x` and read as
   zero, i.e. a capability the header switched on was reported off (D-proof). */
static bool macro_on(const char *out, const char *name) {
    size_t len;
    const char *s = macro_val(out, name, &len);
    char buf[32], *end;
    long v;

    if (!s)
        return false;
    if (len == 4 && memcmp(s, "true", 4) == 0)
        return true;
    if (len == 5 && memcmp(s, "false", 5) == 0)
        return false;
    /* A value longer than this buffer is an expression; presence is all the
       answer that can be given without evaluating it. */
    if (len >= sizeof buf)
        return true;
    memcpy(buf, s, len);
    buf[len] = '\0';
    errno = 0;
    v = strtol(buf, &end, 0);
    if (end == buf)
        return true;                    /* not a number: present means on */
    while (*end == 'L' || *end == 'l' || *end == 'U' || *end == 'u')
        end++;
    if (errno != 0 || *end != '\0')
        return true;                    /* an expression this does not evaluate */
    return v != 0;
}

static bool probe(const char *path, const char *conf, const char *main,
                  const char *const *names, bool *vals, size_t n) {
    const char *cc = getenv("CC");
    char *hdr, *dir, *inc;
    char *argv[9];
    CcRun r = {0};
    size_t i;
    bool ok;

    if (!cc || !*cc)
        cc = "cc";
    hdr = binding_header(path, conf, main);
    dir = dirname_of(hdr);
    inc = xmalloc(strlen(dir) + 3);
    memcpy(inc, "-I", 2);
    strcpy(inc + 2, dir);

    argv[0] = (char *)cc;
    argv[1] = (char *)"-dM";
    argv[2] = (char *)"-E";
    argv[3] = inc;
    argv[4] = (char *)"-x";
    argv[5] = (char *)"c";
    argv[6] = hdr;
    argv[7] = NULL;

    ok = cc_run(argv, &r) == 0;
    for (i = 0; i < n; i++)
        vals[i] = ok && macro_on(r.out ? r.out : "", names[i]);

    free(r.out);
    free(r.err);
    free(inc);
    free(dir);
    free(hdr);
    return ok;
}

static bool table_cap(const OsCap *tab, const char *name, bool *found) {
    size_t i;

    for (i = 0; i < CAP_OS_COUNT; i++) {
        if (strcmp(tab[i].name, name) == 0) {
            *found = true;
            return tab[i].on;
        }
    }
    *found = false;
    return false;
}

static bool os_cap(const TargetCfg *c, const char *name) {
    const char *b = c->binding_path[2] && *c->binding_path[2] ? c->binding_path[2] : NULL;
    bool vals[CAP_OS_COUNT], found;
    size_t i;

    if (!c->hosted || c->os_binding == BIND_NONE || (b && is_none(b)))
        return false;
    if (!b)
        b = "posix";

    if (strcmp(b, "posix") == 0 || strcmp(b, "stdc") == 0) {
        bool on = table_cap(strcmp(b, "posix") == 0 ? os_posix : os_stdc, name, &found);
        return found && on;
    }
    if (strcmp(b, "none") == 0)
        return false;

    for (i = 0; i < CAP_OS_COUNT; i++)
        if (strcmp(os_posix[i].name, name) == 0)
            break;
    if (i == CAP_OS_COUNT)
        return false;
    probe(b, "craft_os_conf.h", "craft_os.h", os_macros, vals, CAP_OS_COUNT);
    return vals[i];
}

static bool thread_cap(const TargetCfg *c, const char *name) {
    const char *b = c->binding_path[1] && *c->binding_path[1] ? c->binding_path[1] : NULL;
    static const char *const names[3] = {
        "SC_THREAD_PARALLEL", "SC_HAS_CLOCK", "SC_HAS_LOCK_FREE_ATOMIC64"
    };
    bool vals[3];
    int i;

    if (c->thread_binding == BIND_NONE || (b && is_none(b)))
        return false;
    if (!b)
        b = "posix";

    i = strcmp(name, "HAS_THREADS") == 0 ? 0 :
        strcmp(name, "HAS_CLOCK") == 0 ? 1 :
        strcmp(name, "HAS_LOCK_FREE_ATOMIC64") == 0 ? 2 : -1;
    if (i < 0)
        return false;

    if (strcmp(b, "single") == 0)
        return i != 0;
    if (strcmp(b, "posix") == 0 || strcmp(b, "c11") == 0)
        return true;

    probe(b, "craft_thread_conf.h", "craft_thread.h", names, vals, 3);
    return vals[i];
}

static bool is_os_cap_name(const char *name) {
    size_t i;

    for (i = 0; i < CAP_OS_COUNT; i++)
        if (strcmp(os_posix[i].name, name) == 0)
            return true;
    return false;
}

static const char *math_binding_base(const TargetCfg *c) {
    const char *b, *slash;

    if (!c || c->math_binding == BIND_NONE)
        return "none";
    b = c->binding_path[3];
    if (!b || !*b)
        return "system";
    slash = strrchr(b, '/');
    return slash ? slash + 1 : b;
}

static bool math_binding_is(const TargetCfg *c, const char *want) {
    return strcmp(math_binding_base(c), want) == 0;
}

bool target_cap(const TargetCfg *c, const char *name) {
    if (!c || !name)
        return false;
    if (strcmp(name, "MATH_BINDING_SYSTEM") == 0)
        return math_binding_is(c, "system");
    if (strcmp(name, "MATH_BINDING_CORE_MATH") == 0)
        return math_binding_is(c, "core-math");
    if (strcmp(name, "MATH_BINDING_NONE") == 0)
        return math_binding_is(c, "none");
    if (strcmp(name, "HAS_GC") == 0) {
        const char *b = c->binding_path[0];

        /* a built-in name "none" is as decisive as BIND_NONE or a none path */
        return c->gc_binding != BIND_NONE && !(b && *b && is_none(b));
    }
    if (strncmp(name, "HAS_", 4) != 0)
        return strcmp(name, "HOSTED") == 0 ? c->hosted :
               strcmp(name, "DEBUG") == 0 ? c->debug : false;
    if (strcmp(name, "HAS_C_SETJMP") == 0)
        return c->c_setjmp;
    if (strcmp(name, "HAS_C_STDIO") == 0)
        return c->c_stdio;
    if (strcmp(name, "HAS_C_STDLIB") == 0)
        return c->c_stdlib;
    if (strcmp(name, "HAS_C_TIME") == 0)
        return c->c_time;
    if (strcmp(name, "HAS_C_MEM") == 0)
        return c->c_mem;
    if (strcmp(name, "HAS_THREADS") == 0 || strcmp(name, "HAS_CLOCK") == 0 ||
        strcmp(name, "HAS_LOCK_FREE_ATOMIC64") == 0)
        return thread_cap(c, name);
    if (is_os_cap_name(name))
        return os_cap(c, name);
    return false;
}

bool target_const(const TargetCfg *c, const char *name, TargetConst *out) {
    if (!c || !name || !out)
        return false;
    out->kind = TC_BOOL;
    out->v.b = false;

    if (strcmp(name, "ARCH") == 0) {
        out->kind = TC_ARCH;
        out->v.e = c->arch;
    } else if (strcmp(name, "OS") == 0) {
        out->kind = TC_OS;
        out->v.e = c->os;
    } else if (strcmp(name, "ENDIAN") == 0) {
        out->kind = TC_ENDIAN;
        out->v.e = c->endian;
    } else if (strcmp(name, "PTR_BITS") == 0) {
        out->kind = TC_U32;
        out->v.u = c->ptr_bits;
    } else if (strcmp(name, "USIZE_BITS") == 0) {
        out->kind = TC_U32;
        out->v.u = c->usize_bits;
    } else if (strcmp(name, "HOSTED") == 0) {
        out->v.b = c->hosted;
    } else if (strcmp(name, "DEBUG") == 0) {
        out->v.b = c->debug;
    } else if (strcmp(name, "MATH_BINDING_SYSTEM") == 0 ||
               strcmp(name, "MATH_BINDING_CORE_MATH") == 0 ||
               strcmp(name, "MATH_BINDING_NONE") == 0) {
        out->v.b = target_cap(c, name);
    } else if (strncmp(name, "HAS_", 4) == 0 &&
               (strcmp(name, "HAS_GC") == 0 ||
                strcmp(name, "HAS_THREADS") == 0 ||
                strcmp(name, "HAS_CLOCK") == 0 ||
                strcmp(name, "HAS_LOCK_FREE_ATOMIC64") == 0 ||
                strcmp(name, "HAS_C_SETJMP") == 0 ||
                strcmp(name, "HAS_C_STDIO") == 0 ||
                strcmp(name, "HAS_C_STDLIB") == 0 ||
                strcmp(name, "HAS_C_TIME") == 0 ||
                strcmp(name, "HAS_C_MEM") == 0 ||
                is_os_cap_name(name))) {
        out->v.b = target_cap(c, name);
    } else {
        return false;
    }
    return true;
}
