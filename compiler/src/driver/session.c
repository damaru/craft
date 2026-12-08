#include "session.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Session *sess_new(const Options *opt) {
    Session *s = xcalloc(1, sizeof *s);

    s->opt = opt;
    s->arena = arena_new();
    s->in = intern_new();
    s->map = srcmap_new();
    s->diags = diags_new(s->map);
    for (size_t i = 0; i < LINT_COUNT; i++)
        if (opt->lint_set[i])
            diags_set_lint(s->diags, (LintId)i, opt->lint[i]);
    return s;
}

static char *slurp(const char *path, size_t *len, const char **why) {
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t cap = 0, n = 0;

    if (!f) {
        *why = strerror(errno);
        return NULL;
    }
    for (;;) {
        if (n == cap) {
            cap = cap ? cap * 2 : 4096;
            buf = xrealloc(buf, cap);
        }
        size_t got = fread(buf + n, 1, cap - n, f);
        n += got;
        if (got == 0) {
            if (ferror(f)) {
                *why = "read error";
                free(buf);
                fclose(f);
                return NULL;
            }
            break;
        }
    }
    fclose(f);
    *len = n;
    *why = NULL;
    return buf;
}

bool sess_load(Session *s, const char *path, FileId *out) {
    size_t len = 0;
    const char *why = NULL;
    char *text = slurp(path, &len, &why);

    if (!text) {
        fprintf(stderr, "safec: error: cannot read %s: %s\n", path, why ? why : "error");
        return false;
    }
    if (len >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0) {
        memmove(text, text + 3, len - 3);
        len -= 3;
    }
    FileId id = srcmap_add(s->map, path, text, len);
    free(text);
    if (out)
        *out = id;
    return true;
}

void sess_free(Session *s) {
    if (!s)
        return;
    diags_free(s->diags);
    srcmap_free(s->map);
    intern_free(s->in);
    arena_free(s->arena);
    free(s);
}
