/* The C preprocessor half of cinclude (cdecl.h, sema f01).

   `cinclude` preprocesses and translates a header for the same target, with
   the same predefined macros, -D/-U and -I as the C compiler that compiles
   the output (spec/language.md §3.3, Q67). This file is the only place that
   runs that compiler, and it runs it through the lowering stage's `cc_run`, so the reader
   never has a probe or a command line of its own.

   Three runs, all with one flag set:

     1. declarations `cc -E` over a generated `#include` line. The output
                      keeps `# 12 "file.h"` line markers, which cdecl_lex.c
                      turns into positions.
     2. macro dump `cc -dM -E` of the same file, and of an empty file. The
                      difference is the macro set the header itself defines;
                      the hash of the predefined dump is the macro-set hash the
                      interface records (Requirement 33, Q158).
    3. macro probe one generated file with a marker token
                      `SC_CINC_PROBE_<i>` before `SC_STR(name)` for each
                      object-like macro. `SC_STR` is the two-level stringify
                      idiom, so the result is the *fully expanded* body as a C
                      string literal, which is what Q67 decides an integer or
                      string macro on; the marker names the macro slot so a
                      missing or odd expansion cannot shift another one.

   Deliberately not here: deciding what a macro means (cmacro.c, f10) and what
   the declarations are (cdecl_parse_*). Nor a probe of the compiler's
   identity: that is `cc_probe`'s, and it is already in the configuration.
   The flag spellings are GNU and Clang (`-E`, `-dM`, `-D`, `-U`, `-I`); an
   MSVC-family driver takes `/E`, `/D`, `/I`, so it reports CC_FAILED rather
   than being guessed at. */

#define _POSIX_C_SOURCE 200809L

#include "cdecl.h"

#include <stdlib.h>
#include <string.h>

#include "base/hash.h"
#include "base/map.h"
#include "base/strbuf.h"
#include "driver/ccdrv.h"

/* --------------------------------------------------------------- plumbing */

typedef struct Args { char **v; size_t n, cap; } Args;

static void arg(Args *a, const char *s) {
    if (a->n + 2 > a->cap) {
        size_t cap = a->cap ? a->cap * 2 : 16;
        char **v = xrealloc(a->v, cap * sizeof *v);

        a->v = v;
        a->cap = cap;
    }
    a->v[a->n] = xmalloc(strlen(s) + 1);
    strcpy(a->v[a->n], s);
    a->n++;
    a->v[a->n] = NULL;
}

static void args_free(Args *a) {
    for (size_t i = 0; i < a->n; i++)
        free(a->v[i]);
    free(a->v);
    memset(a, 0, sizeof *a);
}

static void err_set(char *buf, size_t n, const char *text, const char *detail) {
    if (!buf || !n)
        return;
    if (detail && *detail)
        snprintf(buf, n, "%s: %s", text, detail);
    else
        snprintf(buf, n, "%s", text);
}

/* The common prefix of every run: the driver, the target's C flags, then the
   search and macro flags in the order the user gave them. */
static void base_args(const CPPOpts *o, Args *a) {
    arg(a, o->cc && *o->cc ? o->cc : "cc");
    for (uint32_t i = 0; i < o->ncflags; i++)
        arg(a, o->cflags[i]);
    for (uint32_t i = 0; i < o->nincdirs; i++) {
        arg(a, "-I");
        arg(a, o->incdirs[i]);
    }
    for (uint32_t i = 0; i < o->ndefs; i++) {
        arg(a, "-D");
        arg(a, o->defs[i]);
    }
    for (uint32_t i = 0; i < o->nundefs; i++) {
        arg(a, "-U");
        arg(a, o->undefs[i]);
    }
}

/* Process-local cache of successful preprocessor runs, keyed by SHA-256 of
   argv + input text. Inherited across fork() by parallel build workers. */
typedef struct {
    char key[65];
    char *out;
    size_t len;
} PpCacheEnt;

static Map *g_pp_cache = NULL;
static bool g_pp_cache_atexit = false;

static void pp_cache_free(void) {
    size_t it = 0;
    const void *k = NULL;
    void *v = NULL;

    if (!g_pp_cache)
        return;
    while (map_next(g_pp_cache, &it, &k, &v)) {
        PpCacheEnt *ent = v;
        if (ent) {
            free(ent->out);
            free(ent);
        }
    }
    map_free(g_pp_cache);
    g_pp_cache = NULL;
}

/* One preprocessor run over `text` (fed on stdin via `-x c -`). `dM` selects
   `-dM`; `out` receives a newly allocated stdout string, which the caller
   frees. Results are memoized in `g_pp_cache`. */
static CPPStatus run_pp_text(const CPPOpts *o, bool dM, const char *text, char **out,
                             char *errbuf, size_t errn) {
    Args a = { 0 };
    CcRun r = { 0 };
    const char *src = text ? text : "";
    size_t slen = strlen(src);
    Sha256 h;
    uint8_t dig[32];
    char hex[65];
    int st;

    base_args(o, &a);
    if (dM)
        arg(&a, "-dM");
    arg(&a, "-E");
    arg(&a, "-x");
    arg(&a, "c");
    arg(&a, "-");

    sha256_init(&h);
    for (size_t i = 0; i < a.n; i++) {
        sha256_update(&h, a.v[i], strlen(a.v[i]) + 1);
    }
    sha256_update(&h, "\x01", 1);
    sha256_update(&h, src, slen);
    sha256_final(&h, dig);
    sha256_hex(dig, hex);

    if (g_pp_cache) {
        PpCacheEnt *hit = map_get(g_pp_cache, hex);
        if (hit) {
            args_free(&a);
            char *dup = xmalloc(hit->len + 1);
            memcpy(dup, hit->out, hit->len + 1);
            *out = dup;
            return CPP_OK;
        }
    }

    st = cc_run_stdin(a.v, src, slen, &r);
    args_free(&a);
    if (st != 0) {
        err_set(errbuf, errn, "the C preprocessor failed", r.err);
        free(r.out);
        free(r.err);
        return CPP_CC_FAILED;
    }
    free(r.err);

    if (!g_pp_cache) {
        g_pp_cache = map_new_str();
        if (!g_pp_cache_atexit) {
            atexit(pp_cache_free);
            g_pp_cache_atexit = true;
        }
    }
    {
        size_t olen = r.out ? strlen(r.out) : 0;
        PpCacheEnt *ent = xmalloc(sizeof *ent);
        memcpy(ent->key, hex, 65);
        ent->out = xmalloc(olen + 1);
        if (r.out)
            memcpy(ent->out, r.out, olen + 1);
        else
            ent->out[0] = 0;
        ent->len = olen;
        map_put(g_pp_cache, ent->key, ent);
    }

    *out = r.out;
    return CPP_OK;
}

/* `-I dir` first, for the quoted form: a quoted include searches the
   including file's directory before every -I directory (§3.3). */
typedef struct DirOpts { CPPOpts o; const char **dirs; } DirOpts;

static void with_dir(DirOpts *d, const CPPOpts *o, const char *dir) {
    memset(d, 0, sizeof *d);
    d->o = *o;
    if (!dir || !*dir)
        return;
    d->dirs = xcalloc((size_t)o->nincdirs + 1, sizeof *d->dirs);
    d->dirs[0] = dir;
    for (uint32_t i = 0; i < o->nincdirs; i++)
        d->dirs[i + 1] = o->incdirs[i];
    d->o.incdirs = d->dirs;
    d->o.nincdirs = o->nincdirs + 1;
}

/* ------------------------------------------------------------- macro hash */

static int cmp_line(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* The macro-set hash: the dump's lines, sorted so that an order change is not
   a different configuration, hashed with SHA-256 (Q158). */
static void hash_dump(const char *dump, char hex[65]) {
    char *buf = xmalloc(strlen(dump) + 1);
    char **lines = NULL;
    size_t n = 0, cap = 0;
    char *p = buf;
    Sha256 c;
    uint8_t d[32];

    strcpy(buf, dump);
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

CPPStatus cinc_macro_hash(const CPPOpts *o, char out[65], char *errbuf, size_t errn) {
    char *dump = NULL;
    CPPStatus st;

    out[0] = 0;
    st = run_pp_text(o, true, "", &dump, errbuf, errn);
    if (st != CPP_OK)
        return st;
    hash_dump(dump ? dump : "", out);
    free(dump);
    return CPP_OK;
}

/* -------------------------------------------------------------- the entry */

static char *include_line(const char *header, bool quoted) {
    size_t n = strlen(header) + 32;
    char *s = xmalloc(n);

    if (quoted)
        snprintf(s, n, "#include \"%s\"\n", header);
    else
        snprintf(s, n, "#include <%s>\n", header);
    return s;
}

void cpp_result_free(CPPResult *r) {
    if (!r)
        return;
    free(r->text);
    free(r->dump);
    free(r->base_dump);
    memset(r, 0, sizeof *r);
}

CPPStatus cinc_decls(const CPPOpts *o, const char *header, bool quoted, const char *dir,
                     CPPResult *out, char *errbuf, size_t errn) {
    DirOpts d;
    char *src;
    CPPStatus st;

    memset(out, 0, sizeof *out);
    if (errbuf && errn)
        errbuf[0] = 0;
    with_dir(&d, o, quoted ? dir : NULL);
    src = include_line(header, quoted);
    st = run_pp_text(&d.o, false, src, &out->text, errbuf, errn);
    if (st == CPP_OK)
        st = run_pp_text(&d.o, true, src, &out->dump, errbuf, errn);
    free(src);
    if (st != CPP_OK) {
        free(d.dirs);
        cpp_result_free(out);
        return st;
    }
    out->len = out->text ? strlen(out->text) : 0;
    st = cinc_macro_hash(&d.o, out->macro_hash, errbuf, errn);
    if (st != CPP_OK) {
        free(d.dirs);
        cpp_result_free(out);
        return st;
    }
    /* The dump of an empty file: what the compiler predefines, which the
       macro set subtracts. */
    if (run_pp_text(&d.o, true, "", &out->base_dump, errbuf, errn) != CPP_OK)
        out->base_dump = NULL;
    /* d.o.incdirs still points at d.dirs above: free the search list only
       after the last preprocessor run that reads it. */
    free(d.dirs);
    return CPP_OK;
}

/* ------------------------------------------------------------ macro sets */

static bool is_ws(int c) { return c == ' ' || c == '\t'; }

/* `#define NAME body` or `#define NAME(a, b) body`, one per line in the dump. */
static void parse_define(const char *line, const char **name, size_t *nlen,
                         const char **body, bool *fn, uint32_t *nparams) {
    const char *p = line + 8;      /* past "#define" */

    while (is_ws((unsigned char)*p))
        p++;
    *name = p;
    while (*p && !is_ws((unsigned char)*p) && *p != '(' && *p != '\n')
        p++;
    *nlen = (size_t)(p - *name);
    *fn = *p == '(';
    *nparams = 0;
    if (*fn) {
        bool any = false;

        p++;
        while (*p && *p != ')') {
            if (*p == ',')
                (*nparams)++;
            else if (*p != ' ' && *p != '\t')
                any = true;
            p++;
        }
        if (*p == ')')
            p++;
        /* C99 6.10.3p11: `#define ZERO` is a function-like macro with no
           parameters; the comma count is one less than the parameter count
           only when the list is not empty. */
        if (any)
            (*nparams)++;
    }
    while (is_ws((unsigned char)*p))
        p++;
    *body = p;
}

/* The length of one replacement list: up to the newline that ends its dump
   line (the body points into the whole dump, not a NUL-terminated line),
   with trailing horizontal whitespace trimmed. */
static size_t line_len(const char *body) {
    size_t n = 0;

    while (body[n] && body[n] != '\n' && body[n] != '\r')
        n++;
    while (n && (body[n - 1] == ' ' || body[n - 1] == '\t'))
        n--;
    return n;
}

/* The dump line `base` gives NAME, or NULL when base does not define it.
   A function-like definition has `(` immediately after the name, so the
   name ends there rather than at a blank. */
static const char *base_line(const char *base, const char *name, size_t nlen) {
    const char *p = base;

    while (p && *p) {
        const char *e = strchr(p, '\n');

        if (strncmp(p, "#define ", 8) == 0 && strncmp(p + 8, name, nlen) == 0) {
            char after = p[8 + nlen];

            if (after == ' ' || after == '\t' || after == '\n' || after == 0 ||
                after == '(' || after == '\r')
                return p;
        }
        if (!e)
            break;
        p = e + 1;
    }
    return NULL;
}

/* The parameter names of a function-like macro, from the `(...)` that follows
   its name in a -dM line. Each name (or `...`) is a malloced string; the
   array is malloced and freed with the macro set. */
static char **parse_param_names(const char *p, uint32_t *out_n) {
    char **v = NULL;
    uint32_t n = 0, cap = 0;

    *out_n = 0;
    if (!p || *p != '(')
        return NULL;
    p++;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == ')')
        return NULL;
    for (;;) {
        const char *b;
        size_t len;
        char *name;

        while (*p == ' ' || *p == '\t')
            p++;
        b = p;
        if (*p == '.' && p[1] == '.' && p[2] == '.') {
            p += 3;
        } else {
            while ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
                   (*p >= '0' && *p <= '9') || *p == '_')
                p++;
        }
        len = (size_t)(p - b);
        if (len == 0)
            break;
        if (n == cap) {
            cap = cap ? cap * 2 : 8;
            v = xrealloc(v, cap * sizeof *v);
        }
        name = xmalloc(len + 1);
        memcpy(name, b, len);
        name[len] = 0;
        v[n++] = name;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == ',') {
            p++;
            continue;
        }
        break;
    }
    *out_n = n;
    return v;
}

void cinc_macros(const char *dump, const char *base_dump, Interner *in, CMacroSet *out) {
    const char *p = dump;
    uint32_t cap = 0;

    memset(out, 0, sizeof *out);
    if (!dump)
        return;
    while (*p) {
        const char *e = strchr(p, '\n');
        size_t ln = e ? (size_t)(e - p) : strlen(p);

        if (ln > 8 && strncmp(p, "#define ", 8) == 0) {
            const char *name, *body;
            size_t nlen;
            bool fn;
            uint32_t np;

            parse_define(p, &name, &nlen, &body, &fn, &np);
            if (nlen) {
                const char *was = base_dump ? base_line(base_dump, name, nlen) : NULL;
                bool same = false;

                if (was) {
                    const char *bname, *bbody;
                    size_t bnlen;
                    bool bfn;
                    uint32_t bnp;

                    parse_define(was, &bname, &bnlen, &bbody, &bfn, &bnp);
                    /* A function-like predefined macro is subtracted on the
                       same grounds as an object-like one: same shape, same
                       parameter count, same replacement list. */
                    same = bnlen == nlen && bfn == fn &&
                           (!fn || bnp == np) &&
                           line_len(bbody) == line_len(body) &&
                           memcmp(bbody, body, line_len(body)) == 0;
                }
                if (!same) {
                    CMacro *m;

                    if (out->n == cap) {
                        cap = cap ? cap * 2 : 64;
                        out->v = xrealloc(out->v, cap * sizeof *out->v);
                    }
                    m = &out->v[out->n++];
                    memset(m, 0, sizeof *m);
                    m->name = intern(in, name, nlen);
                    m->text = xmalloc(nlen + 1);
                    memcpy((char *)m->text, name, nlen);
                    ((char *)m->text)[nlen] = 0;
                    m->text_len = nlen;
                    m->body = xmalloc(line_len(body) + 1);
                    memcpy((char *)m->body, body, line_len(body));
                    ((char *)m->body)[line_len(body)] = 0;
                    m->function_like = fn;
                    m->nparams = fn ? np : 0;
                    if (fn) {
                        uint32_t pn = 0;
                        uint32_t want = 0;

                        m->params = parse_param_names(name + nlen, &want);
                        for (uint32_t q = 0; q < want; q++)
                            if (strcmp(m->params[q], "...") != 0)
                                pn++;
                        m->nparams = want;
                        (void)pn;
                    }
                }
            }
        }
        if (!e)
            break;
        p = e + 1;
    }
}

void cinc_macros_free(CMacroSet *set) {
    if (!set)
        return;
    for (uint32_t i = 0; i < set->n; i++) {
        free((char *)set->v[i].text);
        free((char *)set->v[i].body);
        free((char *)set->v[i].expanded);
        if (set->v[i].params) {
            for (uint32_t k = 0; k < set->v[i].nparams; k++)
                free(set->v[i].params[k]);
            free(set->v[i].params);
        }
    }
    free(set->v);
    memset(set, 0, sizeof *set);
}

/* Decodes one C string literal from `p`, returning the end of the literal. */
static const char *decode_string(const char *p, char *out, size_t cap) {
    size_t n = 0;

    if (*p != '"')
        return NULL;
    p++;
    while (*p && *p != '"' && *p != '\n') {
        if (*p == '\\' && p[1]) {
            p++;
            switch (*p) {
            case 'n': if (n + 1 < cap) out[n++] = '\n'; break;
            case 't': if (n + 1 < cap) out[n++] = '\t'; break;
            case 'r': if (n + 1 < cap) out[n++] = '\r'; break;
            case '\\': if (n + 1 < cap) out[n++] = '\\'; break;
            case '"': if (n + 1 < cap) out[n++] = '"'; break;
            default: if (n + 1 < cap) out[n++] = *p; break;
            }
            p++;
            continue;
        }
        if (n + 1 < cap)
            out[n++] = *p;
        p++;
    }
    if (n < cap)
        out[n] = 0;
    else if (cap)
        out[cap - 1] = 0;
    return *p == '"' ? p + 1 : p;
}

CPPStatus cinc_probe(const CPPOpts *o, const char *header, bool quoted, const char *dir,
                     CMacroSet *set, char *errbuf, size_t errn) {
    DirOpts d;
    Sb src;
    char *out = NULL;
    const char *pre = "#define SC_STR(...) SC_STR_(__VA_ARGS__)\n"
                      "#define SC_STR_(...) #__VA_ARGS__\n";
    uint32_t nmac = 0;
    CPPStatus st;

    if (errbuf && errn)
        errbuf[0] = 0;
    for (uint32_t i = 0; i < set->n; i++)
        if (!set->v[i].function_like)
            nmac++;
    if (!nmac)
        return CPP_OK;
    /* The request buffer is grown from the actual request texts: each line
       is `SC_STR(<name>)\\n`, so the length of a name, not a per-macro
       constant, decides how much room is needed. Sb's append is checked for
       overflow and reallocates geometrically, so no append can write past
       the end. */
    sb_init(&src);
    sb_puts(&src, pre);
    {
        char *inc = include_line(header, quoted);

        sb_puts(&src, inc);
        free(inc);
    }
    for (uint32_t i = 0; i < set->n; i++) {
        if (set->v[i].function_like)
            continue;
        /* The marker is an identifier the preprocessor passes through; it
           carries the macro's index so the answer is attributed by name,
           not by position in the output. */
        sb_printf(&src, "SC_CINC_PROBE_%u SC_STR(", i);
        sb_puts(&src, set->v[i].text);
        sb_puts(&src, ")\n");
    }
    with_dir(&d, o, quoted ? dir : NULL);
    st = run_pp_text(&d.o, false, sb_str(&src), &out, errbuf, errn);
    sb_free(&src);
    free(d.dirs);
    if (st != CPP_OK) {
        free(out);
        return st;
    }
    {
        /* Each request line is `SC_CINC_PROBE_<i> "<expansion>"`. The
           header's own declarations also appear in `-E` output, and a macro's
           expansion may be empty or contain a comma; attributing by the
           marker index means none of those can consume another macro's slot. */
        const char *p = out ? out : "";
        const char *const mark = "SC_CINC_PROBE_";
        const size_t marklen = sizeof("SC_CINC_PROBE_") - 1;
        char buf[4096];

        while (*p) {
            const char *eol = strchr(p, '\n');
            const char *line = p;
            size_t ll = eol ? (size_t)(eol - p) : strlen(p);

            while (ll && is_ws((unsigned char)*line)) {
                line++;
                ll--;
            }
            if (ll > marklen && strncmp(line, mark, marklen) == 0) {
                const char *q = line + marklen;
                const char *end = line + ll;
                size_t idx = 0;
                bool digits = false, overflow = false;

                while (q < end && *q >= '0' && *q <= '9') {
                    digits = true;
                    if (idx > set->n)
                        overflow = true;
                    else
                        idx = idx * 10 + (size_t)(*q - '0');
                    q++;
                }
                if (digits && !overflow && idx < set->n &&
                    !set->v[idx].function_like) {
                    while (q < end && is_ws((unsigned char)*q))
                        q++;
                    if (q < end && *q == '"') {
                        const char *e = decode_string(q, buf, sizeof buf);

                        if (e) {
                            free((char *)set->v[idx].expanded);
                            set->v[idx].expanded = xmalloc(strlen(buf) + 1);
                            strcpy((char *)set->v[idx].expanded, buf);
                        }
                    }
                }
            }
            if (!eol)
                break;
            p = eol + 1;
        }
    }
    free(out);
    return CPP_OK;
}
