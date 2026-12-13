#include "srcmap.h"
#include <stdlib.h>
#include <string.h>

struct File {
    char *path;
    char *text;
    size_t len;
    uint32_t *ls;
    size_t nl;
};

struct SrcMap {
    struct File *f;
    uint32_t n, cap;
};

SrcMap *srcmap_new(void) {
    return xcalloc(1, sizeof(SrcMap));
}

static void lines_build(struct File *f) {
    size_t cap = 16;

    f->ls = base_calloc_n(cap, sizeof *f->ls, "srcmap line table");
    f->ls[0] = 0;
    f->nl = 1;
    for (size_t i = 0; i < f->len; i++) {
        if (f->text[i] != '\n')
            continue;
        if (f->nl == cap) {
            cap = base_cap_grow(cap, f->nl + 1, sizeof *f->ls, "srcmap line table");
            f->ls = base_realloc_n(f->ls, cap, sizeof *f->ls, "srcmap line table");
        }
        f->ls[f->nl++] = (uint32_t)(i + 1);
    }
}

FileId srcmap_add(SrcMap *m, const char *path, const char *text, size_t len) {
    size_t pl;
    struct File *f;

    /* The boundary is exclusive on purpose.  A file's last byte sits at offset
       len - 1 stored in a uint32_t (Pos.off), so len must be <= UINT32_MAX - 1;
       and the copy below allocates len + 1 bytes, which wraps to 0 on a host
       whose size_t is 32 bits.  With `len > UINT32_MAX` a file of exactly
       UINT32_MAX bytes passed the check and xmalloc'd 4 GiB before copying
       that many bytes out of the caller's buffer. */
    if (len > UINT32_MAX - 1) {
        fprintf(stderr, "%s: file too large\n", path);
        abort();
    }
    pl = strlen(path);
    if (m->n == m->cap) {
        m->cap = base_cap_grow(m->cap, m->n + 1, sizeof *m->f, "srcmap file");
        m->f = base_realloc_n(m->f, m->cap, sizeof *m->f, "srcmap file");
    }
    f = &m->f[m->n];
    f->path = xmalloc(pl + 1);
    memcpy(f->path, path, pl + 1);
    f->text = xmalloc(len + 1);
    if (len)
        memcpy(f->text, text, len);
    f->text[len] = '\0';
    f->len = len;
    lines_build(f);
    return m->n++;
}

const char *srcmap_path(const SrcMap *m, FileId f) {
    return m->f[f].path;
}

const char *srcmap_text(const SrcMap *m, FileId f, size_t *len) {
    if (len)
        *len = m->f[f].len;
    return m->f[f].text;
}

LineCol srcmap_linecol(const SrcMap *m, Pos p) {
    const struct File *f = &m->f[p.file];
    size_t lo = 0, hi = f->nl;
    LineCol lc;

    while (hi - lo > 1) {
        size_t mid = lo + (hi - lo) / 2;
        if (f->ls[mid] <= p.off)
            lo = mid;
        else
            hi = mid;
    }
    lc.line = (uint32_t)(lo + 1);
    lc.col = p.off - f->ls[lo] + 1;
    return lc;
}

void srcmap_free(SrcMap *m) {
    if (!m)
        return;
    for (uint32_t i = 0; i < m->n; i++) {
        free(m->f[i].path);
        free(m->f[i].text);
        free(m->f[i].ls);
    }
    free(m->f);
    free(m);
}
