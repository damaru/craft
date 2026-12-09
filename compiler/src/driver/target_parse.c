/* Target-description files: `key = value` lines with `#` comments.  Every
 * key is applied through tcfg_set, so a file and the command line cannot
 * drift apart. */

#include "driver/target.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "base/codes.h"

/* The target text is itself a source file for the diagnostics: it has an
 * origin and line numbers, and diag_add addresses a SrcMap entry.  Diags
 * exposes no public accessor for that map (target.h is frozen for M6a), so
 * this one file registers the text through the map that diags_new was given. */
#include "base/diag_int.h"

typedef enum { KB_BOOL, KB_UINT, KB_INT, KB_TEXT, KB_LIST, KB_LAYOUT } KeyKind;

typedef struct { const char *file, *set; KeyKind kind; } KeyRow;

static const KeyRow keys[] = {
    { "arch", "arch", KB_TEXT },
    { "os", "os", KB_TEXT },
    { "endian", "endian", KB_TEXT },
    { "ptr_bits", "ptr-bits", KB_UINT },
    { "usize_bits", "usize-bits", KB_UINT },
    { "hosted", "hosted", KB_BOOL },
    { "debug", "debug", KB_BOOL },
    { "gc_binding", "gc_binding", KB_TEXT },
    { "thread_binding", "thread_binding", KB_TEXT },
    { "os_binding", "os_binding", KB_TEXT },
    { "math", "math", KB_TEXT },
    { "math_binding", "math_binding", KB_TEXT },
    { "c_setjmp", "c-setjmp", KB_BOOL },
    { "c_stdio", "c-stdio", KB_BOOL },
    { "c_stdlib", "c-stdlib", KB_BOOL },
    { "c_time", "c-time", KB_BOOL },
    { "c_mem", "c-mem", KB_BOOL },
    { "entropy", "entropy", KB_INT },
    { "poll_interval_ms", "poll-interval-ms", KB_UINT },
    { "cflags", "cflags", KB_LIST },
    { "link", "link", KB_LIST },
    { "features", "features", KB_LIST },
    { "c_char_signed", "c_char_signed", KB_BOOL },
    { "max_align", "max_align", KB_UINT },
    { "simd", "simd", KB_TEXT },
};

static const char *const prims[] = {
    "i16", "i32", "i64", "f32", "f64", "ptr", "fnptr", "usize", "isize",
    "c_char", "c_short", "c_int", "c_long", "c_longlong", "c_ssize",
    "bool", "char",
};

typedef struct { char **v; size_t n, cap; } Seen;

static bool seen_has(const Seen *s, const char *k) {
    size_t i;

    for (i = 0; i < s->n; i++)
        if (strcmp(s->v[i], k) == 0)
            return true;
    return false;
}

static void seen_add(Seen *s, const char *k) {
    size_t len = strlen(k) + 1;

    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 8;
        s->v = xrealloc(s->v, s->cap * sizeof *s->v);
    }
    s->v[s->n] = xmalloc(len);
    memcpy(s->v[s->n], k, len);
    s->n++;
}

static void seen_free(Seen *s) {
    size_t i;

    for (i = 0; i < s->n; i++)
        free(s->v[i]);
    free(s->v);
}

static void trim(const char **b, const char **e) {
    while (*b < *e && isspace((unsigned char)**b))
        (*b)++;
    while (*e > *b && isspace((unsigned char)(*e)[-1]))
        (*e)--;
}

static bool all_digits(const char *s, size_t n) {
    size_t i;

    if (n == 0)
        return false;
    for (i = 0; i < n; i++)
        if (!isdigit((unsigned char)s[i]))
            return false;
    return true;
}

static bool is_integer(const char *s, size_t n) {
    if (n && (s[0] == '-' || s[0] == '+'))
        return all_digits(s + 1, n - 1);
    return all_digits(s, n);
}

static bool is_bool(const char *s, size_t n) {
    static const char *const words[] = { "0", "1", "true", "false", "yes", "no" };
    size_t i;

    for (i = 0; i < sizeof words / sizeof words[0]; i++)
        if (strlen(words[i]) == n && memcmp(words[i], s, n) == 0)
            return true;
    return false;
}

static const char *kind_name(KeyKind k) {
    switch (k) {
    case KB_BOOL: return "a bool";
    case KB_UINT: return "a number";
    case KB_INT: return "an integer";
    case KB_LIST: return "a list";
    case KB_LAYOUT: return "a size or alignment";
    default: return "a value";
    }
}

/* Resolve a file key to the spelling tcfg_set expects.  Hyphens and
 * underscores are interchangeable; layout keys are `size_<prim>` and
 * `align_<prim>`.  `buf` holds the canonical key and must outlive the call
 * to tcfg_set. */
static bool resolve_key(const char *key, size_t n, char *buf, size_t cap,
                        const char **set, KeyKind *kind) {
    size_t i;

    if (n == 0 || n >= cap)
        return false;
    for (i = 0; i < n; i++)
        buf[i] = key[i] == '-' ? '_' : key[i];
    buf[n] = '\0';
    for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (strcmp(buf, keys[i].file) == 0) {
            *set = keys[i].set;
            *kind = keys[i].kind;
            return true;
        }
    }
    if (strncmp(buf, "size_", 5) == 0 || strncmp(buf, "align_", 6) == 0) {
        const char *p = buf + (buf[0] == 's' ? 5 : 6);

        for (i = 0; i < sizeof prims / sizeof prims[0]; i++) {
            if (strcmp(p, prims[i]) == 0) {
                *set = buf;
                *kind = KB_LAYOUT;
                return true;
            }
        }
    }
    return false;
}

static void parse_line(Diags *d, FileId f, uint32_t line_off,
                       const char *b, const char *e, TargetCfg *io, Seen *seen,
                       bool *ok) {
    const char *eq = memchr(b, '=', (size_t)(e - b));
    const char *kb, *ke, *vb, *ve;
    char kbuf[64], *val;
    const char *set = NULL;
    KeyKind kind = KB_TEXT;
    size_t len;

    if (!eq) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: expected 'key = value'");
        *ok = false;
        return;
    }
    kb = b;
    ke = eq;
    trim(&kb, &ke);
    vb = eq + 1;
    ve = e;
    trim(&vb, &ve);
    if (kb == ke) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: missing key before '='");
        *ok = false;
        return;
    }
    if (!resolve_key(kb, (size_t)(ke - kb), kbuf, sizeof kbuf, &set, &kind)) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: unknown key '%.*s'", (int)(ke - kb), kb);
        *ok = false;
        return;
    }
    if (seen_has(seen, set)) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: duplicate key '%.*s'", (int)(ke - kb), kb);
        *ok = false;
        return;
    }
    len = (size_t)(ve - vb);
    if (kind != KB_LIST && len == 0) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: key '%.*s' needs a value", (int)(ke - kb), kb);
        *ok = false;
        return;
    }
    if ((kind == KB_UINT || kind == KB_LAYOUT) && !all_digits(vb, len)) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: key '%.*s' expects %s, got '%.*s'",
                 (int)(ke - kb), kb, kind_name(kind), (int)len, vb);
        *ok = false;
        return;
    }
    if (kind == KB_INT && !is_integer(vb, len)) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: key '%.*s' expects %s, got '%.*s'",
                 (int)(ke - kb), kb, kind_name(kind), (int)len, vb);
        *ok = false;
        return;
    }
    if (kind == KB_BOOL && !is_bool(vb, len)) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: key '%.*s' expects %s, got '%.*s'",
                 (int)(ke - kb), kb, kind_name(kind), (int)len, vb);
        *ok = false;
        return;
    }
    val = xmalloc(len + 1);
    memcpy(val, vb, len);
    val[len] = '\0';
    if (tcfg_set(io, set, val) != 0) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: invalid value '%.*s' for key '%.*s'",
                 (int)len, vb, (int)(ke - kb), kb);
        free(val);
        *ok = false;
        return;
    }
    free(val);
    if (strcmp(set, "poll-interval-ms") == 0 && io->poll_interval_ms == 0) {
        diag_add(d, SEV_ERROR, E_114, (Pos){ f, line_off },
                 "target file: 'poll_interval_ms' must not be zero");
        *ok = false;
        return;
    }
    seen_add(seen, set);
}

bool target_parse_text(const char *text, size_t n, const char *origin,
                       TargetCfg *io, Diags *d) {
    FileId f = srcmap_add((SrcMap *)d->m, origin ? origin : "<target>", text, n);
    Seen seen = { 0 };
    bool ok = true;
    size_t off = 0;

    while (off < n) {
        size_t eol = off, start = off;
        const char *b, *e;

        while (eol < n && text[eol] != '\n')
            eol++;
        for (; start < eol; start++)
            if (text[start] == '#')
                break;
        b = text + off;
        e = text + start;
        trim(&b, &e);
        if (b < e)
            parse_line(d, f, (uint32_t)off, b, e, io, &seen, &ok);
        off = eol < n ? eol + 1 : n;
    }
    seen_free(&seen);
    return ok;
}
