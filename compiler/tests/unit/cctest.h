#ifndef SC_TESTS_CCTEST_H
#define SC_TESTS_CCTEST_H

/*
 * Helpers for tests that build and run generated C with $CC:
 *   Cct t;
 *   cct_init(&t);                       -- reserve scratch paths (in $TMPDIR)
 *   cct_write(&t, source);              -- write the C text to t.src
 *   cct_cc(&t, flags, nflags);          -- run $CC, capture diagnostics
 *   cct_run(&t);                        -- run the built program, capture output
 *   cct_free(&t);
 * The last compile and run status is in t.status; t.out/t.err hold the text.
 * This header uses only C11 plus <sys/wait.h>.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>

#define CCT_PATH_MAX 512

typedef struct Cct {
    char src[CCT_PATH_MAX], exe[CCT_PATH_MAX], out[CCT_PATH_MAX], err[CCT_PATH_MAX];
    char *out_text, *err_text;
    int status;
} Cct;

typedef struct { char *p; size_t n, cap; } CctBuf;

static inline void cct_grow(CctBuf *b, size_t need) {
    size_t cap = b->cap ? b->cap : 128;

    while (cap < b->n + need + 1)
        cap *= 2;
    if (cap != b->cap) {
        char *p = realloc(b->p, cap);

        if (!p)
            abort();
        b->p = p;
        b->cap = cap;
    }
}

static inline void cct_putn(CctBuf *b, const char *s, size_t n) {
    cct_grow(b, n);
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = '\0';
}

static inline void cct_puts(CctBuf *b, const char *s) {
    cct_putn(b, s, strlen(s));
}

static inline void cct_putc_(CctBuf *b, char c) {
    cct_putn(b, &c, 1);
}

static inline void cct_putq(CctBuf *b, const char *s) {
    cct_putc_(b, '\'');

    for (; *s; s++) {
        if (*s == '\'')
            cct_puts(b, "'\\''");
        else
            cct_putc_(b, *s);
    }
    cct_putc_(b, '\'');
}

static inline void cct_buf_free(CctBuf *b) {
    free(b->p);
    b->p = NULL;
    b->n = b->cap = 0;
}

static inline char *cct_dup(const char *s) {
    size_t n = strlen(s);
    char *p = malloc(n + 1);

    if (!p)
        abort();
    memcpy(p, s, n + 1);
    return p;
}

static inline char *cct_read(const char *path) {
    FILE *f = fopen(path, "rb");
    CctBuf b = { 0 };
    char chunk[4096];
    size_t n;

    if (!f)
        return cct_dup("");
    cct_puts(&b, "");
    while ((n = fread(chunk, 1, sizeof chunk, f)) > 0)
        cct_putn(&b, chunk, n);
    fclose(f);
    return b.p;
}

static inline bool cct_slot(char *dst, const char *tag) {
    const char *tmp = getenv("TMPDIR");
    unsigned base = (unsigned)time(NULL);
    unsigned pid = (unsigned)getpid();

    if (!tmp || !*tmp)
        tmp = "/tmp";
    for (unsigned k = 0; k < 1000; k++) {
        FILE *f;

        snprintf(dst, CCT_PATH_MAX, "%s/safec-cctest-%u-%u-%u-%s", tmp, pid, base, k, tag);
        f = fopen(dst, "wx");
        if (f) {
            fclose(f);
            return true;
        }
    }
    dst[0] = '\0';
    return false;
}

static inline bool cct_init(Cct *t) {
    memset(t, 0, sizeof *t);
    if (!cct_slot(t->src, "src") || !cct_slot(t->exe, "exe") ||
        !cct_slot(t->out, "out") || !cct_slot(t->err, "err"))
        return false;
    remove(t->exe);
    t->out_text = cct_dup("");
    t->err_text = cct_dup("");
    return true;
}

static inline void cct_free(Cct *t) {
    remove(t->src);
    remove(t->exe);
    remove(t->out);
    remove(t->err);
    free(t->out_text);
    free(t->err_text);
    t->out_text = t->err_text = NULL;
}

static inline bool cct_write(Cct *t, const char *source) {
    FILE *f = fopen(t->src, "w");
    bool ok = f && fputs(source, f) >= 0;

    if (f && fclose(f) != 0)
        ok = false;
    return ok;
}

static inline int cct_status(int rc) {
    if (rc == -1)
        return -1;
    if (WIFEXITED(rc))
        return WEXITSTATUS(rc);
    if (WIFSIGNALED(rc))
        return 128 + WTERMSIG(rc);
    return rc;
}

static inline int cct_finish(Cct *t, int rc) {
    free(t->out_text);
    free(t->err_text);
    t->out_text = cct_read(t->out);
    t->err_text = cct_read(t->err);
    t->status = cct_status(rc);
    return t->status;
}

static inline int cct_cc(Cct *t, const char *const *flags, size_t nflags) {
    CctBuf b = { 0 };
    const char *cc = getenv("CC");
    int rc;

    if (!cc || !*cc)
        cc = "cc";
    cct_puts(&b, cc);
    for (size_t i = 0; i < nflags; i++) {
        cct_putc_(&b, ' ');
        cct_putq(&b, flags[i]);
    }
    cct_puts(&b, " -x c ");
    cct_putq(&b, t->src);
    cct_puts(&b, " -o ");
    cct_putq(&b, t->exe);
    cct_puts(&b, " > ");
    cct_putq(&b, t->out);
    cct_puts(&b, " 2> ");
    cct_putq(&b, t->err);
    rc = system(b.p);
    cct_buf_free(&b);
    return cct_finish(t, rc);
}

static inline int cct_compile(Cct *t, const char *source, const char *const *flags, size_t nflags) {
    if (!cct_write(t, source))
        return t->status = -1;
    return cct_cc(t, flags, nflags);
}

static inline int cct_run(Cct *t) {
    CctBuf b = { 0 };
    int rc;

    cct_putq(&b, t->exe);
    cct_puts(&b, " > ");
    cct_putq(&b, t->out);
    cct_puts(&b, " 2> ");
    cct_putq(&b, t->err);
    rc = system(b.p);
    cct_buf_free(&b);
    return cct_finish(t, rc);
}

#endif
