#define _POSIX_C_SOURCE 200809L

#include "tcfg.h"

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
    t->endian = 1;                                   /* little-endian hosts */
    t->hosted = true;
    t->gc_binding = 1;
    t->thread_binding = 1;
    t->os_binding = 1;
    t->math_binding = 1;
    t->c_setjmp = t->c_stdio = t->c_stdlib = t->c_time = t->c_mem = true;
    t->entropy = 0;
    t->poll_interval_ms = 10;

    /* the default layout model: 8/16/32/64-bit integers, word, f32, f64, char */
    t->prim[0].size = 1; t->prim[0].align = 1;
    t->prim[1].size = 2; t->prim[1].align = 2;
    t->prim[2].size = 4; t->prim[2].align = 4;
    t->prim[3].size = 8; t->prim[3].align = 8;
    t->prim[4].size = t->ptr_bits / 8; t->prim[4].align = t->ptr_bits / 8;
    t->prim[5].size = 4; t->prim[5].align = 4;
    t->prim[6].size = 8; t->prim[6].align = 8;
    t->prim[7].size = 4; t->prim[7].align = 4;

    if (uname(&u) == 0) {
        if (strcmp(u.machine, "x86_64") == 0 || strcmp(u.machine, "amd64") == 0)
            t->arch = 1;                             /* TARCH_X86_64 */
        else if (strcmp(u.machine, "aarch64") == 0 || strcmp(u.machine, "arm64") == 0)
            t->arch = 2;                             /* TARCH_AARCH64 */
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

int tcfg_set(TargetCfg *t, const char *key, const char *val) {
    bool b = false;

    if (strcmp(key, "arch") == 0) {
        t->arch = strcmp(val, "x86_64") == 0 ? 1 : strcmp(val, "aarch64") == 0 ? 2 : 0;
        return 0;
    }
    if (strcmp(key, "os") == 0) {
        t->os = strcmp(val, "linux") == 0 ? 1 : strcmp(val, "darwin") == 0 ? 2 : 0;
        return 0;
    }
    if (strcmp(key, "endian") == 0) {
        t->endian = strcmp(val, "big") == 0 ? 2 : 1;
        return 0;
    }
    if (strcmp(key, "ptr-bits") == 0) {
        uint32_t bits = (uint32_t)strtoul(val, NULL, 10);

        if (bits != 32 && bits != 64)
            return -1;
        t->ptr_bits = bits;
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
    if (strcmp(key, "gc") == 0 || strcmp(key, "thread") == 0 || strcmp(key, "os-binding") == 0 ||
        strcmp(key, "math") == 0) {
        int n = (int)strtol(val, NULL, 10);

        if (key[0] == 'g')
            t->gc_binding = n;
        else if (key[0] == 't')
            t->thread_binding = n;
        else if (key[0] == 'o')
            t->os_binding = n;
        else
            t->math_binding = n;
        return 0;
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
