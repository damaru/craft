#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "base.h"
#include "base/diag.h"
#include "base/codes.h"
#include "base/hash.h"
#include "base/map.h"
#include "driver/ccdrv.h"

static char *dupstr(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

/* Locate `#define NAME...` in a -dM dump; returns the value span or NULL. */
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
            while (end > v && end[-1] == '\r')
                end--;
            while (end > v && (end[-1] == ' ' || end[-1] == '\t'))
                end--;
            *len = (size_t)(end - v);
            return v;
        }
        p = e ? e + 1 : NULL;
    }
    return NULL;
}

static bool present(const char *out, const char *name) {
    size_t len;

    return macro_val(out, name, &len) != NULL;
}

static bool macro_int(const char *out, const char *name, long *v) {
    size_t len;
    const char *s = macro_val(out, name, &len);
    char buf[64], *end;

    if (!s || len >= sizeof buf)
        return false;
    memcpy(buf, s, len);
    buf[len] = 0;
    errno = 0;
    *v = strtol(buf, &end, 10);
    while (*end == ' ' || *end == '\t')
        end++;
    return errno == 0 && end != buf && *end == 0;
}

static int cmp_line(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void hash_dump(const char *out, char hex[65]) {
    char *buf = dupstr(out);
    char **lines = NULL;
    size_t n = 0, cap = 0;
    char *p = buf;
    Sha256 c;
    uint8_t d[32];

    while (*p) {
        char *e = strchr(p, '\n');

        if (e)
            *e = 0;
        if (*p) {
            if (n == cap) {
                cap = cap ? cap * 2 : 64;
                lines = xrealloc(lines, cap * sizeof *lines);
            }
            lines[n++] = p;
        }
        if (!e)
            break;
        p = e + 1;
    }
    if (n)
        qsort(lines, n, sizeof *lines, cmp_line);
    sha256_init(&c);
    for (size_t i = 0; i < n; i++) {
        sha256_update(&c, lines[i], strlen(lines[i]));
        sha256_update(&c, "\n", 1);
    }
    sha256_final(&c, d);
    sha256_hex(d, hex);
    free(lines);
    free(buf);
}

static void set_version(CcInfo *out, long major, long minor, long patch) {
    char buf[64];

    free(out->version);
    out->major = (int)major;
    out->minor = (int)minor;
    snprintf(buf, sizeof buf, "%ld.%ld.%ld", major, minor, patch);
    out->version = dupstr(buf);
}

static void identify(CcInfo *out, const char *dump) {
    long major = 0, minor = 0, patch = 0;

    if (present(dump, "__clang__")) {
        out->fam = CC_CLANG;
        free(out->name);
        out->name = dupstr("clang");
        macro_int(dump, "__clang_major__", &major);
        macro_int(dump, "__clang_minor__", &minor);
        if (!macro_int(dump, "__clang_patchlevel__", &patch))
            patch = 0;
        set_version(out, major, minor, patch);
    } else if (present(dump, "__GNUC__")) {
        out->fam = CC_GCC;
        free(out->name);
        out->name = dupstr("gcc");
        macro_int(dump, "__GNUC__", &major);
        macro_int(dump, "__GNUC_MINOR__", &minor);
        if (!macro_int(dump, "__GNUC_PATCHLEVEL__", &patch))
            patch = 0;
        set_version(out, major, minor, patch);
    } else if (present(dump, "_MSC_VER")) {
        long ver = 0;

        out->fam = CC_MSVC;
        free(out->name);
        out->name = dupstr("msvc");
        if (macro_int(dump, "_MSC_VER", &ver)) {
            major = ver / 100;
            minor = ver % 100;
        }
        set_version(out, major, minor, 0);
    }
}

/* Release what cc_probe allocated for `out`. A failed probe returns false
   and nothing else ever owns these strings: the caller reads "false" as "no
   usable C compiler", so the three strings set up before the compiler ran
   leaked on every failed probe (D-parser). */
static void info_release(CcInfo *out) {
    free(out->path);
    free(out->name);
    free(out->version);
    out->path = out->name = out->version = NULL;
    out->fam = CC_UNKNOWN;
}

static Map *g_cc_probe_cache;

static void cc_probe_cache_free(void) {
    size_t it = 0;
    const void *k = NULL;
    void *v = NULL;

    if (!g_cc_probe_cache)
        return;
    while (map_next(g_cc_probe_cache, &it, &k, &v)) {
        CcInfo *ci = (CcInfo *)v;

        free((void *)k);
        if (ci) {
            info_release(ci);
            free(ci);
        }
    }
    map_free(g_cc_probe_cache);
    g_cc_probe_cache = NULL;
}

bool cc_probe(const char *cc, CcInfo *out, Diags *d) {
    const char *path = cc && *cc ? cc : "cc";
    char *argv[] = {(char *)path, (char *)"-dM", (char *)"-E",
                    (char *)"-x", (char *)"c", (char *)"/dev/null", NULL};
    CcRun r = {0};
    long flt = 0;
    int st;

    memset(out, 0, sizeof *out);
    if (g_cc_probe_cache) {
        const CcInfo *hit = (const CcInfo *)map_get(g_cc_probe_cache, path);

        if (hit) {
            *out = *hit;
            out->path = dupstr(hit->path ? hit->path : path);
            out->name = dupstr(hit->name ? hit->name : "unknown");
            out->version = dupstr(hit->version ? hit->version : "unknown");
            return true;
        }
    }
    out->fam = CC_UNKNOWN;
    out->path = dupstr(path);
    out->name = dupstr("unknown");
    out->version = dupstr("unknown");
    out->flt_eval_method = 0;

    st = cc_run(argv, &r);
    if (st != 0) {
        if (d) {
            DiagId id = diag_add(d, SEV_ERROR, E_410, (Pos){0, 0},
                                 "cannot probe C compiler '%s' (status %d)",
                                 path, st);
            if (r.err && *r.err)
                diag_note(d, id, (Pos){0, 0}, "%s", r.err);
        }
        free(r.out);
        free(r.err);
        info_release(out);
        return false;
    }

    identify(out, r.out ? r.out : "");
    hash_dump(r.out ? r.out : "", out->macro_hash);
    if (macro_int(r.out ? r.out : "", "__FLT_EVAL_METHOD__", &flt))
        out->flt_eval_method = (int)flt;

    free(r.out);
    free(r.err);
    if (out->flt_eval_method != 0) {
        if (d)
            diag_add(d, SEV_ERROR, E_409, (Pos){0, 0},
                     "C compiler '%s' reports __FLT_EVAL_METHOD__ %d; "
                     "only 0 is supported", path, out->flt_eval_method);
        info_release(out);
        return false;
    }
    {
        CcInfo *saved = xmalloc(sizeof *saved);

        *saved = *out;
        saved->path = dupstr(out->path);
        saved->name = dupstr(out->name);
        saved->version = dupstr(out->version);
        if (!g_cc_probe_cache) {
            g_cc_probe_cache = map_new_str();
            atexit(cc_probe_cache_free);
        }
        map_put(g_cc_probe_cache, dupstr(path), saved);
    }
    return true;
}
