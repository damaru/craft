#define _POSIX_C_SOURCE 200809L

#include "tcfg.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>

static bool is64(void) { return sizeof(void *) == 8; }

void tcfg_host(TargetCfg *t) {
    struct utsname u;

    memset(t, 0, sizeof *t);
    t->ptr_bits = (uint32_t)(8 * sizeof(void *));
    t->usize_bits = t->ptr_bits;
    t->endian = 0;                                   /* END_LITTLE */
    t->hosted = true;
    t->gc_binding = 1;
    t->thread_binding = 1;
    t->os_binding = 1;
    t->math_binding = 1;
    t->c_setjmp = t->c_stdio = t->c_stdlib = t->c_time = t->c_mem = true;
    t->entropy = 0;
    t->poll_interval_ms = 10;
    t->c_char_signed = true;
    t->has_c_ssize = true;
    t->max_align = 16;
    t->simd = SIMD_PORTABLE;

    /* the default layout model: 8/16/32/64-bit integers, word, f32, f64, char */
    t->prim[0].size = 1; t->prim[0].align = 1;
    t->prim[1].size = 2; t->prim[1].align = 2;
    t->prim[2].size = 4; t->prim[2].align = 4;
    t->prim[3].size = 8; t->prim[3].align = 8;
    t->prim[4].size = t->ptr_bits / 8; t->prim[4].align = t->ptr_bits / 8;
    t->prim[5].size = 4; t->prim[5].align = 4;
    t->prim[6].size = 8; t->prim[6].align = 8;
    t->prim[7].size = 4; t->prim[7].align = 4;
    t->prim[8].size = 1; t->prim[8].align = 1;       /* bool */
    t->prim[9].size = t->ptr_bits / 8; t->prim[9].align = t->ptr_bits / 8;   /* fnptr */
    t->prim[10].size = t->usize_bits / 8; t->prim[10].align = t->usize_bits / 8; /* usize */
    t->prim[11].size = t->usize_bits / 8; t->prim[11].align = t->usize_bits / 8; /* isize */
    t->prim[12].size = 1; t->prim[12].align = 1;     /* c_char */
    t->prim[13].size = 2; t->prim[13].align = 2;     /* c_short */
    t->prim[14].size = 4; t->prim[14].align = 4;     /* c_int */
    t->prim[15].size = t->ptr_bits / 8; t->prim[15].align = t->ptr_bits / 8; /* c_long */
    t->prim[16].size = 8; t->prim[16].align = 8;     /* c_longlong */
    t->prim[17].size = t->ptr_bits / 8; t->prim[17].align = t->ptr_bits / 8; /* c_ssize */

    if (uname(&u) == 0) {
        if (strcmp(u.machine, "x86_64") == 0 || strcmp(u.machine, "amd64") == 0)
            t->arch = 1;                             /* TARCH_X86_64 */
        else if (strcmp(u.machine, "aarch64") == 0 || strcmp(u.machine, "arm64") == 0)
            t->arch = 3;                             /* ARCH_AARCH64 */
        if (strcmp(u.sysname, "Linux") == 0)
            t->os = 1;                               /* TOS_LINUX */
        else if (strcmp(u.sysname, "Darwin") == 0)
            t->os = 2;
    }
    t->has[0] = is64();
}

static int parse_bool(const char *v, bool *out) {
    if (strcmp(v, "1") == 0 || strcmp(v, "true") == 0 || strcmp(v, "yes") == 0) {
        *out = true;
        return 0;
    }
    if (strcmp(v, "0") == 0 || strcmp(v, "false") == 0 || strcmp(v, "no") == 0) {
        *out = false;
        return 0;
    }
    return -1;
}

static int parse_u32(const char *v, uint32_t *out) {
    char *end = NULL;
    unsigned long x;

    if (!v || !*v)
        return -1;
    x = strtoul(v, &end, 10);
    if (!end || *end)
        return -1;
    *out = (uint32_t)x;
    return 0;
}

static void free_list(char **v, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++)
        free(v[i]);
    free(v);
}

static int set_list(char ***vp, uint32_t *np, const char *val, bool comma) {
    char **v = NULL;
    uint32_t n = 0;
    const char *p = val ? val : "";

    free_list(*vp, *np);
    *vp = NULL;
    *np = 0;
    while (*p) {
        const char *start, *end;
        char *s;
        size_t len;

        while (*p && (comma ? *p == ',' : isspace((unsigned char)*p)))
            p++;
        if (!*p)
            break;
        start = p;
        while (*p && (comma ? *p != ',' : !isspace((unsigned char)*p)))
            p++;
        end = p;
        while (end > start && isspace((unsigned char)end[-1]))
            end--;
        len = (size_t)(end - start);
        if (len == 0)
            continue;
        s = xmalloc(len + 1);
        memcpy(s, start, len);
        s[len] = '\0';
        v = xrealloc(v, (n + 1) * sizeof *v);
        v[n++] = s;
    }
    *vp = v;
    *np = n;
    return 0;
}

static int binding_index(const char *key) {
    if (strcmp(key, "gc") == 0 || strcmp(key, "gc-binding") == 0 || strcmp(key, "gc_binding") == 0)
        return 0;
    if (strcmp(key, "thread") == 0 || strcmp(key, "thread-binding") == 0 || strcmp(key, "thread_binding") == 0)
        return 1;
    if (strcmp(key, "os-binding") == 0 || strcmp(key, "os_binding") == 0)
        return 2;
    if (strcmp(key, "math") == 0 || strcmp(key, "math-binding") == 0 || strcmp(key, "math_binding") == 0)
        return 3;
    return -1;
}

static int set_binding(int *field, char **slot, const char *val) {
    char *end = NULL;
    long n;

    if (!val || !*val)
        return -1;
    n = strtol(val, &end, 10);
    free(*slot);
    *slot = NULL;
    if (end != val && *end == '\0') {
        *field = (int)n;
        return 0;
    }
    /* A name without '/' is a built-in binding (none, posix, single, ...);
       anything with a path separator is a binding header path. */
    *field = strchr(val, '/') ? BIND_PATH : BIND_BUILTIN;
    *slot = strdup(val);
    return *slot ? 0 : -1;
}

static int set_layout(TargetCfg *t, const char *key, const char *val) {
    static const struct { const char *name; int idx; } keys[] = {
        { "i16", 1 }, { "i32", 2 }, { "i64", 3 }, { "f32", 5 }, { "f64", 6 },
        { "ptr", 4 }, { "fnptr", 9 }, { "usize", 10 }, { "isize", 11 },
        { "c_char", 12 }, { "c_short", 13 }, { "c_int", 14 }, { "c_long", 15 },
        { "c_longlong", 16 }, { "c_ssize", 17 }, { "bool", 8 }, { "char", 7 },
    };
    bool size;
    const char *p;
    uint32_t x;
    size_t i;

    if (strncmp(key, "size_", 5) == 0) { size = true; p = key + 5; }
    else if (strncmp(key, "size-", 5) == 0) { size = true; p = key + 5; }
    else if (strncmp(key, "align_", 6) == 0) { size = false; p = key + 6; }
    else if (strncmp(key, "align-", 6) == 0) { size = false; p = key + 6; }
    else return -1;
    for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (strcmp(p, keys[i].name) != 0)
            continue;
        if (parse_u32(val, &x) != 0)
            return -1;
        if (size)
            t->prim[keys[i].idx].size = x;
        else
            t->prim[keys[i].idx].align = x;
        return 0;
    }
    return -1;
}

int tcfg_set(TargetCfg *t, const char *key, const char *val) {
    bool b = false;

    if (strcmp(key, "arch") == 0) {
        static const char *const arch_names[] = {
            "x86", "x86_64", "arm32", "aarch64", "riscv32", "riscv64", "wasm32"
        };
        int i;

        for (i = 0; i < 7; i++)
            if (strcmp(val, arch_names[i]) == 0) {
                t->arch = i;
                return 0;
            }
        t->arch = 7;                                 /* ARCH_OTHER */
        return 0;
    }
    if (strcmp(key, "os") == 0) {
        static const char *const os_names[] = {
            "freestanding", "linux", "macos", "windows", "freebsd", "netbsd", "openbsd"
        };
        int i;

        if (strcmp(val, "darwin") == 0) {
            t->os = 2;                               /* macOS */
            return 0;
        }
        for (i = 0; i < 7; i++)
            if (strcmp(val, os_names[i]) == 0) {
                t->os = i;
                return 0;
            }
        t->os = 7;                                   /* OS_OTHER */
        return 0;
    }
    if (strcmp(key, "endian") == 0) {
        t->endian = strcmp(val, "big") == 0 ? 1 : 0;
        return 0;
    }
    if (strcmp(key, "ptr-bits") == 0) {
        uint32_t bits = (uint32_t)strtoul(val, NULL, 10);

        if (bits != 32 && bits != 64)
            return -1;
        t->ptr_bits = bits;
        /* derived widths follow the pointer width on the ABIs the compiler
           supports (ILP32 for 32, LP64 for 64); an explicit size_ key can
           still override any of them afterwards (ISS-130 item 7) */
        {
            uint32_t b = bits / 8;

            t->prim[4].size = b;  t->prim[4].align = b;    /* ptr */
            t->prim[9].size = b;  t->prim[9].align = b;    /* fnptr */
            t->prim[10].size = b; t->prim[10].align = b;   /* usize */
            t->prim[11].size = b; t->prim[11].align = b;   /* isize */
            t->prim[15].size = b; t->prim[15].align = b;   /* c_long */
            t->prim[17].size = b; t->prim[17].align = b;   /* c_ssize */
        }
        return 0;
    }
    if (strcmp(key, "usize-bits") == 0) {
        t->usize_bits = (uint32_t)strtoul(val, NULL, 10);
        return 0;
    }
    if (strcmp(key, "hosted") == 0) {
        if (parse_bool(val, &b) != 0)
            return -1;
        t->hosted = b;
        return 0;
    }
    if (strcmp(key, "debug") == 0 || strcmp(key, "test-mode") == 0) {
        if (parse_bool(val, &b) != 0)
            return -1;
        if (key[0] == 'd')
            t->debug = b;
        else
            t->test_mode = b;
        return 0;
    }
    {
        int bi = binding_index(key);

        if (bi >= 0) {
            int *field = bi == 0 ? &t->gc_binding : bi == 1 ? &t->thread_binding :
                         bi == 2 ? &t->os_binding : &t->math_binding;
            return set_binding(field, &t->binding_path[bi], val);
        }
    }
    if (strcmp(key, "c-setjmp") == 0 || strcmp(key, "c-stdio") == 0 ||
        strcmp(key, "c-stdlib") == 0 || strcmp(key, "c-time") == 0 || strcmp(key, "c-mem") == 0) {
        if (parse_bool(val, &b) != 0)
            return -1;
        if (strcmp(key, "c-setjmp") == 0)
            t->c_setjmp = b;
        else if (strcmp(key, "c-stdio") == 0)
            t->c_stdio = b;
        else if (strcmp(key, "c-stdlib") == 0)
            t->c_stdlib = b;
        else if (strcmp(key, "c-time") == 0)
            t->c_time = b;
        else
            t->c_mem = b;
        return 0;
    }
    if (strcmp(key, "entropy") == 0) {
        t->entropy = (int)strtol(val, NULL, 10);
        return 0;
    }
    if (strcmp(key, "poll-interval-ms") == 0) {
        t->poll_interval_ms = (uint32_t)strtoul(val, NULL, 10);
        return 0;
    }
    if (strcmp(key, "name") == 0) {
        free(t->name);
        t->name = strdup(val);
        return t->name ? 0 : -1;
    }
    if (strcmp(key, "c-char-signed") == 0 || strcmp(key, "c_char_signed") == 0) {
        if (parse_bool(val, &b) != 0)
            return -1;
        t->c_char_signed = b;
        return 0;
    }
    if (strcmp(key, "has-c-ssize") == 0 || strcmp(key, "has_c_ssize") == 0) {
        if (parse_bool(val, &b) != 0)
            return -1;
        t->has_c_ssize = b;
        return 0;
    }
    if (strcmp(key, "max-align") == 0 || strcmp(key, "max_align") == 0)
        return parse_u32(val, &t->max_align);
    if (strcmp(key, "cflags") == 0)
        return set_list(&t->cflags, &t->ncflags, val, false);
    if (strcmp(key, "link") == 0)
        return set_list(&t->link, &t->nlink, val, false);
    if (strcmp(key, "features") == 0)
        return set_list(&t->features, &t->nfeatures, val, true);
    if (strcmp(key, "simd") == 0) {
        if (strcmp(val, "portable") == 0)
            t->simd = SIMD_PORTABLE;
        else if (strcmp(val, "vector_size") == 0)
            t->simd = SIMD_VECTOR_SIZE;
        else
            return -1;
        return 0;
    }
    {
        int r = set_layout(t, key, val);

        if (r == 0)
            return 0;
    }
    return -1;
}

void tcfg_text(const TargetCfg *t, char *buf, size_t n) {
    int i;
    size_t off = 0;

    off += (size_t)snprintf(buf + off, n > off ? n - off : 0,
                            "arch=%d\nos=%d\nendian=%d\nptr-bits=%u\nusize-bits=%u\n"
                            "hosted=%d\ndebug=%d\ntest-mode=%d\n",
                            t->arch, t->os, t->endian, t->ptr_bits, t->usize_bits,
                            t->hosted ? 1 : 0, t->debug ? 1 : 0, t->test_mode ? 1 : 0);
    off += (size_t)snprintf(buf + off, n > off ? n - off : 0,
                            "gc=%d\nthread=%d\nos-binding=%d\nmath=%d\n"
                            "c-setjmp=%d\nc-stdio=%d\nc-stdlib=%d\nc-time=%d\nc-mem=%d\n"
                            "entropy=%d\npoll-interval-ms=%u\n",
                            t->gc_binding, t->thread_binding, t->os_binding, t->math_binding,
                            t->c_setjmp ? 1 : 0, t->c_stdio ? 1 : 0, t->c_stdlib ? 1 : 0,
                            t->c_time ? 1 : 0, t->c_mem ? 1 : 0, t->entropy, t->poll_interval_ms);
    for (i = 0; i < 24; i++)
        off += (size_t)snprintf(buf + off, n > off ? n - off : 0, "prim%d=%u:%u\n",
                                i, t->prim[i].size, t->prim[i].align);
    for (i = 0; i < 32; i++)
        if (t->has[i])
            off += (size_t)snprintf(buf + off, n > off ? n - off : 0, "has%d=1\n", i);
}
