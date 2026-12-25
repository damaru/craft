#include "lower/cwriter.h"

#include <inttypes.h>
#include <stdarg.h>
#include <string.h>

#define CW_CHUNK_CAP 4096

typedef struct BufChunk BufChunk;
struct BufChunk {
    BufChunk *next;
    size_t n, cap;
    char data[];
};

typedef struct {
    BufChunk *head, *tail;
    size_t total;
    char last_ch;
    FileId map_file;
    uint32_t map_line;
    bool map_valid;
} Buf;

typedef struct {
    const char *hdr;
    bool angle;
} Inc;

struct Cw {
    Arena *a;
    const SrcMap *sm;
    const LayoutModel *model;
    const char *display_path;
    bool line_directives;
    TyCtx *tctx;
    const char *unit_path;
    bool pub_external;
    bool shared_types;
    Cw *share;                 /* keys shared across a multi-unit build */
    bool hir_units;            /* real HIR unit emission, not a unit-test fixture */
    bool fp_contract_on;       /* relaxed unit: #pragma STDC FP_CONTRACT ON (Q203) */
    /* Why the last emit_unit stopped. The driver deletes the partial C, so a
       comment inside that file is never seen; the layer that reports the
       failure reads this instead. */
    char emit_err[256];

    Buf sec[CW_NSEC];

    char **keys;
    size_t nkeys, keycap;
    Inc *incs;
    size_t nincs, inccap;
    LayoutChk *chks;
    size_t nchks, chkcap;
    unsigned next_chk;
};

static BufChunk *buf_ensure(Cw *w, Buf *b, size_t need) {
    BufChunk *c = b->tail;
    size_t cap;

    if (c && c->cap - c->n >= need)
        return c;
    cap = need > CW_CHUNK_CAP ? need : CW_CHUNK_CAP;
    c = arena_alloc(w->a, sizeof *c + cap);
    c->cap = cap;
    if (b->tail)
        b->tail->next = c;
    else
        b->head = c;
    b->tail = c;
    return c;
}

static void buf_putn(Cw *w, Buf *b, const char *s, size_t n) {
    BufChunk *c;
    size_t i;

    if (n == 0)
        return;
    c = buf_ensure(w, b, n);
    memcpy(c->data + c->n, s, n);
    c->n += n;
    b->total += n;
    b->last_ch = s[n - 1];
    if (b->map_valid)
        for (i = 0; i < n; i++)
            if (s[i] == '\n')
                b->map_line++;
}

static void buf_putc(Cw *w, Buf *b, char c) {
    buf_putn(w, b, &c, 1);
}

static void buf_puts(Cw *w, Buf *b, const char *s) {
    buf_putn(w, b, s, strlen(s));
}

static void buf_nl(Cw *w, Buf *b) {
    if (b->total != 0 && b->last_ch != '\n')
        buf_putc(w, b, '\n');
}

static uint64_t hash_key(const char *s) {
    uint64_t h = UINT64_C(1469598103934665603);

    while (*s) {
        h ^= (unsigned char)*s++;
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static void once_rehash(Cw *w, size_t cap) {
    char **slot = arena_alloc(w->a, cap * sizeof *slot);
    char **old = w->keys;
    size_t oldcap = w->keycap;
    size_t i;

    /* The key table is open-addressed, so the old array is sparse: walk every
       slot, not the first nkeys entries (that read NULL past the used prefix
       and dropped keys once a unit had more than ~21 helpers). */
    for (i = 0; i < oldcap; i++) {
        const char *k = old[i];
        size_t j;

        if (!k)
            continue;
        j = (size_t)hash_key(k) & (cap - 1);
        while (slot[j] != NULL)
            j = (j + 1) & (cap - 1);
        slot[j] = old[i];
    }
    w->keys = slot;
    w->keycap = cap;
}

static void once_reserve(Cw *w) {
    size_t cap = w->keycap ? w->keycap : 32;

    if (w->keys == NULL) {
        once_rehash(w, cap);
        return;
    }
    if ((w->nkeys + 1) * 10 < w->keycap * 7)
        return;
    while ((w->nkeys + 1) * 10 >= cap * 7)
        cap *= 2;
    once_rehash(w, cap);
}

Cw *cw_new(Arena *a, const SrcMap *sm, const char *display_path, bool line_directives) {
    Cw *w = arena_alloc(a, sizeof *w);

    memset(w, 0, sizeof *w);
    w->a = a;
    w->sm = sm;
    w->model = NULL;
    w->display_path = display_path ? display_path : "<input>";
    w->line_directives = line_directives;
    w->next_chk = 0;
    return w;
}

void cw_set_tyctx(Cw *w, TyCtx *tc) {
    w->tctx = tc;
}

TyCtx *cw_tyctx(const Cw *w) {
    return w->tctx;
}

void cw_set_unit_path(Cw *w, const char *canon) {
    w->unit_path = canon ? arena_strndup(w->a, canon, strlen(canon)) : NULL;
}

const char *cw_unit_path(const Cw *w) {
    return w->unit_path;
}

void cw_set_emit_err(Cw *w, const char *msg) {
    if (w == NULL)
        return;
    if (msg == NULL)
        w->emit_err[0] = '\0';
    else
        snprintf(w->emit_err, sizeof w->emit_err, "%s", msg);
}

const char *cw_emit_err(const Cw *w) {
    return w != NULL ? w->emit_err : "";
}

void cw_set_pub_external(Cw *w, bool on) {
    if (w)
        w->pub_external = on;
}

bool cw_pub_external(const Cw *w) {
    return w && w->pub_external;
}

void cw_set_shared_types(Cw *w, bool on) {
    if (w)
        w->shared_types = on;
}

void cw_free(Cw *w) {
    (void)w;                    /* every allocation belongs to the arena */
}

void cw_printf(Cw *w, CwSec s, const char *fmt, ...) {
    va_list ap, ap2;
    Buf *b = &w->sec[s];
    BufChunk *c;
    int n;

    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n <= 0) {
        va_end(ap2);
        return;
    }
    c = buf_ensure(w, b, (size_t)n + 1);
    vsnprintf(c->data + c->n, c->cap - c->n, fmt, ap2);
    va_end(ap2);
    if (b->map_valid) {
        for (int i = 0; i < n; i++)
            if (c->data[c->n + (size_t)i] == '\n')
                b->map_line++;
    }
    c->n += (size_t)n;
    b->total += (size_t)n;
    b->last_ch = c->data[c->n - 1];
}

bool cw_once_shared(Cw *w, const char *key) {
    if (!w)
        return false;
    if (w->share && w->share != w)
        return cw_once(w->share, key);
    return cw_once(w, key);
}

void cw_share_with(Cw *w, Cw *owner) {
    if (w && owner && owner != w)
        w->share = owner;
}

bool cw_once(Cw *w, const char *key) {
    size_t i;

    once_reserve(w);
    i = (size_t)hash_key(key) & (w->keycap - 1);
    while (w->keys[i] != NULL) {
        if (strcmp(w->keys[i], key) == 0)
            return false;
        i = (i + 1) & (w->keycap - 1);
    }
    w->keys[i] = arena_strndup(w->a, key, strlen(key));
    w->nkeys++;
    return true;
}

void cw_include(Cw *w, const char *hdr, bool angle) {
    size_t i;

    for (i = 0; i < w->nincs; i++)
        if (w->incs[i].angle == angle && strcmp(w->incs[i].hdr, hdr) == 0)
            return;
    if (w->nincs == w->inccap) {
        size_t cap = w->inccap ? w->inccap * 2 : 8;
        Inc *ni = arena_alloc(w->a, cap * sizeof *ni);
        if (w->nincs != 0)
            memcpy(ni, w->incs, w->nincs * sizeof *ni);
        w->incs = ni;
        w->inccap = cap;
    }
    w->incs[w->nincs].hdr = arena_strndup(w->a, hdr, strlen(hdr));
    w->incs[w->nincs].angle = angle;
    w->nincs++;
}

static void put_escaped(Cw *w, Buf *b, const char *s) {
    static const char hex[] = "0123456789abcdef";

    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '\\' || c == '"') {
            buf_putc(w, b, '\\');
            buf_putc(w, b, (char)c);
        } else if (c < 0x20 || c == 0x7f) {
            buf_putc(w, b, '\\');
            buf_putc(w, b, hex[c >> 4]);
            buf_putc(w, b, hex[c & 15]);
        } else {
            buf_putc(w, b, (char)c);
        }
    }
}

void cw_line(Cw *w, CwSec s, Pos p) {
    const char *path;
    LineCol lc;
    Buf *b = &w->sec[s];

    if (!w->line_directives)
        return;
    path = w->sm ? srcmap_path(w->sm, p.file) : NULL;
    if (path == NULL)
        path = w->display_path;
    lc = w->sm ? srcmap_linecol(w->sm, p) : (LineCol){1, 1};
    if (b->map_valid && b->map_file == p.file && b->map_line == lc.line)
        return;
    buf_nl(w, b);
    buf_puts(w, b, "#line ");
    {
        char num[24];
        int n = snprintf(num, sizeof num, "%u", lc.line);
        if (n > 0)
            buf_putn(w, b, num, (size_t)n);
    }
    buf_puts(w, b, " \"");
    put_escaped(w, b, path);
    buf_puts(w, b, "\"\n");
    b->map_file = p.file;
    b->map_line = lc.line;
    b->map_valid = true;
}

/* The file path and 1-based line/column a runtime check reports for p. Falls
   back to the display path when the writer has no source map (the unit-test
   path), so the emitted literal is never NULL. */
void cw_pos_loc(const Cw *w, Pos p, const char **file, unsigned *line,
                unsigned *col) {
    const char *path = w->sm ? srcmap_path(w->sm, p.file) : NULL;
    LineCol lc = w->sm ? srcmap_linecol(w->sm, p) : (LineCol){1, 1};

    if (path == NULL)
        path = w->display_path;
    if (file)
        *file = path;
    if (line)
        *line = lc.line;
    if (col)
        *col = lc.col;
}

unsigned cw_layout_chk(Cw *w, LchkKind k, const char *c_expr, uint64_t expect, const char *what) {
    LayoutChk *c;
    unsigned id = w->next_chk++;

    if (w->nchks == w->chkcap) {
        size_t cap = w->chkcap ? w->chkcap * 2 : 8;
        LayoutChk *nc = arena_alloc(w->a, cap * sizeof *nc);
        if (w->nchks != 0)
            memcpy(nc, w->chks, w->nchks * sizeof *nc);
        w->chks = nc;
        w->chkcap = cap;
    }
    c = &w->chks[w->nchks++];
    c->id = id;
    c->kind = k;
    c->c_expr = c_expr ? arena_strndup(w->a, c_expr, strlen(c_expr)) : NULL;
    c->expect = expect;
    c->what = what ? arena_strndup(w->a, what, strlen(what)) : NULL;
    return id;
}

const LayoutChk *cw_checks(const Cw *w, size_t *n) {
    if (n)
        *n = w->nchks;
    return w->chks;
}

static void write_incs(Cw *w, FILE *out, const char *skip) {
    size_t i;

    for (i = 0; i < w->nincs; i++) {
        if (skip != NULL && strcmp(w->incs[i].hdr, skip) == 0)
            continue;
        if (w->incs[i].angle)
            fprintf(out, "#include <%s>\n", w->incs[i].hdr);
        else
            fprintf(out, "#include \"%s\"\n", w->incs[i].hdr);
    }
}

static void write_checks(Cw *w, FILE *out) {
    size_t i;

    for (i = 0; i < w->nchks; i++) {
        const LayoutChk *c = &w->chks[i];
        fprintf(out, "typedef char sc_layout_chk_%u[(%s == %" PRIu64 ") ? 1 : -1];\n",
                c->id, c->c_expr ? c->c_expr : "0", c->expect);
    }
}

static void write_sec(Cw *w, FILE *out, CwSec s) {
    BufChunk *c;

    for (c = w->sec[s].head; c; c = c->next)
        if (c->n != 0)
            fwrite(c->data, 1, c->n, out);
}

void cw_write(Cw *w, FILE *out) {
    int s;

    fputs(w->fp_contract_on ? "#pragma STDC FP_CONTRACT ON\n"
                            : "#pragma STDC FP_CONTRACT OFF\n", out);
    for (s = 0; s < CW_NSEC; s++) {
        if (w->shared_types &&
            (s == CW_TYPES_FWD || s == CW_TYPES || s == CW_PROTOS))
            continue;
        if (s == CW_INCLUDES)
            write_incs(w, out, NULL);
        write_sec(w, out, (CwSec)s);
        /* A check names the tag and reads its fields, so it must follow the
           CW_TYPES definitions, not precede them. */
        if (s == CW_TYPES)
            write_checks(w, out);
    }
}

void cw_write_includes(Cw *w, FILE *out, const char *skip) {
    write_incs(w, out, skip);
}

void cw_write_fwd(Cw *w, FILE *out) {
    write_sec(w, out, CW_TYPES_FWD);
}

void cw_write_types(Cw *w, FILE *out) {
    write_sec(w, out, CW_TYPES);
    write_checks(w, out);
}

void cw_write_protos(Cw *w, FILE *out) {
    /* Prototypes for ordinary functions and the extern declarations of pub
       globals share CW_PROTOS, and both belong in the shared header. */
    write_sec(w, out, CW_PROTOS);
}

Arena *cw_arena(const Cw *w) {
    return w->a;
}

void cw_set_model(Cw *w, const LayoutModel *m) {
    w->model = m;
}

void cw_set_line_directives(Cw *w, bool on) {
    if (w)
        w->line_directives = on;
}

void cw_set_fp_contract(Cw *w, bool on) {
    if (w)
        w->fp_contract_on = on;
}

const LayoutModel *cw_model(const Cw *w) {
    return w->model;
}

void cw_set_hir_units(Cw *w, bool on) {
    if (w)
        w->hir_units = on;
}

bool cw_hir_units(const Cw *w) {
    return w && w->hir_units;
}
