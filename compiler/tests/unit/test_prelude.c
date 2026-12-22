#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* b32 + M4p P14: the builtins of spec/language.md §13.1 must be prelude names,
   and every prelude name is declared in exactly one of the units of prelude/.
   Read the table from the repository (CRAFT_REPO, exported by the Makefile)
   rather than hard-coding it, so a new row surfaces here.

   The inventory is read from the text of prelude/NAME.craft, not from one file: the
   prelude scope is the union of the pub declarations of the nine units, so a
   name declared in two of them is a defect even when the loader happens to
   hide it.  Only a `pub` top-level item is a prelude name (prelude_load copies
   the unit's exports): that is why prelude/c99.craft declares no prelude name,
   per §13.1's last bullet ("the C99 library table brings no name into scope"),
   even though it declares `free`.  A method or associated function
   (`Option.ok_or`, `gc.new`) is reached through its type and is not a prelude
   name either (§13.1 Q181, M4p P01/P03). */
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    long len;
    char *buf;

    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (len = ftell(f)) < 0 ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    buf = malloc((size_t)len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    buf[len] = 0;
    fclose(f);
    return buf;
}

static char *read_repo_file(const char *rel) {
    const char *repo = getenv("CRAFT_REPO");
    char path[4096];

    if (repo && *repo)
        snprintf(path, sizeof path, "%s/%s", repo, rel);
    else
        snprintf(path, sizeof path, "../%s", rel);
    return read_file(path);
}

/* ---- the declared names, one record per (name, unit) ---- */

#define PRELUDE_NAME_MAX 64
#define PRELUDE_UNIT_MAX 64

typedef struct {
    char name[PRELUDE_NAME_MAX];
    char unit[PRELUDE_UNIT_MAX];
} Decl;

typedef struct {
    Decl *v;
    size_t n, cap;
} Decls;

static void fail(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    sc_fails++;
}

static void decls_add(Decls *d, const char *name, const char *unit) {
    if (d->n == d->cap) {
        size_t cap = d->cap ? d->cap * 2 : 64;
        Decl *v = realloc(d->v, cap * sizeof *v);

        if (!v)
            abort();
        d->v = v;
        d->cap = cap;
    }
    snprintf(d->v[d->n].name, sizeof d->v[d->n].name, "%s", name);
    snprintf(d->v[d->n].unit, sizeof d->v[d->n].unit, "%s", unit);
    d->n++;
}

static const Decl *decls_find(const Decls *d, const char *name) {
    for (size_t i = 0; i < d->n; i++)
        if (strcmp(d->v[i].name, name) == 0)
            return &d->v[i];
    return NULL;
}

static bool ident_start(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static bool ident_char(char c) {
    return ident_start(c) || (c >= '0' && c <= '9');
}

/* Blank out comments in place, keeping newlines and string literals, so the
   canonical text of a BLOCKED entry never counts as a declaration. */
static void strip_comments(char *s) {
    size_t i = 0;

    while (s[i]) {
        if (s[i] == '"' || s[i] == '\'') {
            char q = s[i++];

            while (s[i] && s[i] != q) {
                if (s[i] == '\\' && s[i + 1])
                    i++;
                i++;
            }
            if (s[i])
                i++;
        } else if (s[i] == '/' && s[i + 1] == '/') {
            while (s[i] && s[i] != '\n')
                s[i++] = ' ';
        } else if (s[i] == '/' && s[i + 1] == '*') {
            s[i++] = ' ';
            s[i++] = ' ';
            while (s[i] && !(s[i] == '*' && s[i + 1] == '/')) {
                if (s[i] != '\n')
                    s[i] = ' ';
                i++;
            }
            if (s[i]) {
                s[i++] = ' ';
                if (s[i])
                    s[i++] = ' ';
            }
        } else {
            i++;
        }
    }
}

static const char *skip_space(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r')
        p++;
    return p;
}

static bool word_at(const char *p, const char *w) {
    size_t n = strlen(w);

    return strncmp(p, w, n) == 0 && !ident_char(p[n]);
}

/* One declaration per line in prelude/NAME.craft.  `pub [unsafe] keyword` starts it:
   record the name that follows, except for a method, whose name follows the
   receiver's parameter list and is not a prelude name.  `named` must list
   every named pub item form that prelude_load puts in the prelude scope
   (fn is handled separately); a missing one makes both the scope check and
   the duplicate check blind to that declaration. */
static void scan_line(Decls *d, const char *unit, const char *line) {
    static const char *const named[] = {
        "struct", "union", "enum", "requirement", "type", "const", "var",
        "law", NULL
    };
    const char *p = skip_space(line);
    bool pub = false;
    char name[PRELUDE_NAME_MAX];
    size_t n;

    if (word_at(p, "pub")) {
        pub = true;
        p = skip_space(p + 3);
    }
    if (!pub)
        return;
    if (word_at(p, "unsafe"))
        p = skip_space(p + 6);

    if (word_at(p, "fn")) {
        const char *start, *e, *q;

        p = skip_space(p + 2);
        if (!ident_start(*p))
            return;
        start = p;
        e = p;
        while (ident_char(*e))
            e++;
        q = skip_space(e);
        /* `fn T(args).name(...)` or `fn gc.name(...)`: a method, reached
           through its type, and not a prelude name (§13.1 Q181). */
        if (*q == '.')
            return;
        if (*q == '(') {
            int depth = 0;

            for (; *q; q++) {
                if (*q == '(')
                    depth++;
                else if (*q == ')' && --depth == 0)
                    break;
            }
            q = skip_space(q + (*q ? 1 : 0));
            if (*q == '.')
                return;
        }
        n = (size_t)(e - start);
        if (n == 0 || n >= sizeof name)
            return;
        memcpy(name, start, n);
        name[n] = 0;
        decls_add(d, name, unit);
        return;
    }
    for (uint32_t k = 0; named[k]; k++) {
        if (!word_at(p, named[k]))
            continue;
        p = skip_space(p + strlen(named[k]));
        n = 0;
        while (ident_char(p[n]) && n + 1 < sizeof name) {
            name[n] = p[n];
            n++;
        }
        name[n] = 0;
        if (n)
            decls_add(d, name, unit);
        return;
    }
}

/* Scan one unit's text into `d` and check every declared name is in the loaded
   prelude scope (so the scanner and prelude_load agree on the inventory). */
static void scan_unit(Sema *s, Decls *d, const char *unit, char *text) {
    char *line = text;

    strip_comments(text);
    while (line && *line) {
        char *nl = strchr(line, '\n');

        if (nl)
            *nl = 0;
        size_t before = d->n;

        scan_line(d, unit, line);
        for (size_t i = before; i < d->n; i++)
            if (!scope_member(prelude_scope(s),
                              intern(s->in, d->v[i].name, strlen(d->v[i].name))))
                fail("test_prelude: %s declares %s, which prelude_load does not "
                     "put in the prelude scope", unit, d->v[i].name);
        line = nl ? nl + 1 : NULL;
    }
}

static int cmp_str(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

/* Scan every prelude/NAME.craft.  Returns the number of units found. */
static uint32_t scan_prelude(Sema *s, Decls *d) {
    const char *repo = getenv("CRAFT_REPO");
    char dir[4096];
    char files[32][PRELUDE_UNIT_MAX];
    uint32_t nfiles = 0;
    DIR *dh;
    struct dirent *de;

    if (repo && *repo)
        snprintf(dir, sizeof dir, "%s/compiler/prelude", repo);
    else
        snprintf(dir, sizeof dir, "prelude");
    dh = opendir(dir);
    if (!dh) {
        fail("test_prelude: cannot open %s", dir);
        return 0;
    }
    while ((de = readdir(dh)) != NULL) {
        size_t n = strlen(de->d_name);

        if (n < 7 || strcmp(de->d_name + n - 6, ".craft") != 0)
            continue;
        if (n >= PRELUDE_UNIT_MAX || nfiles >= 32)
            continue;
        memcpy(files[nfiles], de->d_name, n + 1);
        nfiles++;
    }
    closedir(dh);
    qsort(files, nfiles, sizeof files[0], cmp_str);
    for (uint32_t i = 0; i < nfiles; i++) {
        char path[4096 + PRELUDE_UNIT_MAX + 2];
        size_t dl = strlen(dir), fl = strlen(files[i]);
        char *text;

        if (dl + 1 + fl + 1 > sizeof path) {
            fail("test_prelude: %s/%s is too long a path", dir, files[i]);
            continue;
        }
        memcpy(path, dir, dl);
        path[dl] = '/';
        memcpy(path + dl + 1, files[i], fl + 1);
        text = read_file(path);
        if (!text) {
            fail("test_prelude: cannot read %s", path);
            continue;
        }
        scan_unit(s, d, files[i], text);
        free(text);
    }
    return nfiles;
}

/* Walk the first table of §13.1.  Each name cell is `code`, possibly several
   separated by commas.  An entry with a receiver (`gc.new`) or a field
   (`.len`) is not a name in the prelude scope: `gc` is M4 P03's constructor
   and `.len` is a field, so both are skipped here. */
static void check_builtin_table(const Decls *d, char *spec) {
    const char *beg = strstr(spec, "### 13.1 Builtin functions");
    const char *end = beg ? strstr(beg, "### 13.2") : NULL;
    const char *stop = end ? end : (beg ? beg + strlen(beg) : NULL);
    const char *p;
    uint32_t checked = 0;

    CHECK(beg != NULL);
    CHECK(end != NULL);
    if (!beg || !end)
        return;
    /* Integer methods are their own table after the builtin prose. */
    {
        const char *prose = strstr(beg, "Every builtin is a safe function");

        if (prose && prose < end)
            stop = prose;
    }
    for (p = beg; p < stop; p++) {
        const char *tick, *close;
        char *q;
        char name[PRELUDE_NAME_MAX];
        size_t n;

        const char *cell_end;

        if (*p != '\n' || p + 2 >= stop || p[1] != '|' || p[2] != ' ')
            continue;
        cell_end = memchr(p + 2, '|', (size_t)(stop - p - 2));
        if (!cell_end || cell_end >= stop)
            continue;
        tick = memchr(p + 2, '`', (size_t)(cell_end - p - 2));
        if (!tick || tick >= cell_end)
            continue;
        while (tick && tick < cell_end) {
            const Decl *hit;

            close = memchr(tick + 1, '`', (size_t)(cell_end - tick - 1));
            if (!close)
                break;
            n = (size_t)(close - tick - 1);
            if (n == 0 || n >= sizeof name) {
                tick = memchr(close + 1, '`', (size_t)(cell_end - close - 1));
                continue;
            }
            memcpy(name, tick + 1, n);
            name[n] = 0;
            for (q = name; *q && *q != '('; q++)
                ;
            *q = 0;
            if (strchr(name, '.') || strcmp(name, "len") == 0) {
                /* gc.* / .len: not a prelude-scope name (M4 P03, §13.1). */
                tick = memchr(close + 1, '`', (size_t)(cell_end - close - 1));
                continue;
            }
            if (*name) {
                hit = decls_find(d, name);
                if (!hit)
                    fail("test_prelude: §13.1 builtin %s is not declared by any "
                         "prelude unit", name);
                checked++;
            }
            tick = memchr(close + 1, '`', (size_t)(cell_end - close - 1));
        }
    }
    /* The table has 19 standalone builtin names; guard against a parser slip
       that silently checks nothing. */
    CHECK(checked >= 19);
}

int main(void) {
    Sema *s = sema_new(NULL);
    Sym i32 = intern(s->in, "i32", 3);
    Sym vec = intern(s->in, "vec", 3);
    Sym mask = intern(s->in, "mask", 4);
    Sym f16 = intern(s->in, "f16", 3);
    Sym select = intern(s->in, "select", 6);
    Sym inline_ = intern(s->in, "inline", 6);
    HirDef *d;

    d = prelude_prim(s, i32);
    CHECK(d != NULL);
    CHECK_EQ_INT(d->kind, DK_PRIM);
    CHECK(prelude_prim(s, i32) == d);                 /* cached */
    CHECK(prelude_prim(s, vec) != NULL);
    CHECK_EQ_INT(prelude_prim(s, vec)->kind, DK_CTOR);
    CHECK_EQ_INT(prelude_prim(s, mask)->kind, DK_CTOR);
    CHECK(prelude_prim(s, intern(s->in, "not_a_type", 10)) == NULL);

    CHECK_EQ_INT(prelude_reserved(s, f16), RS_ALWAYS);
    CHECK(prelude_is_reserved(s, f16));
    CHECK_EQ_INT(prelude_reserved(s, select), RS_TYPEPOS);
    CHECK(!prelude_is_reserved(s, select));           /* only in type position */
    CHECK_EQ_INT(prelude_reserved(s, inline_), RS_PRAGMA);
    CHECK_EQ_INT(prelude_reserved(s, i32), RS_NONE);

    CHECK(prelude_load(s) > 0);
    CHECK(wk_get(s, WK_OPTION) != NULL);
    CHECK_EQ_STR(intern_str(s->in, wk_get(s, WK_RESULT)->name, NULL), "Result");
    CHECK(scope_member(prelude_scope(s), intern(s->in, "Option", 6)) != NULL);
    CHECK(scope_member(prelude_scope(s), intern(s->in, "Result", 6)) != NULL);

    {
        char *spec = read_repo_file("spec/language.md");
        Decls decls = { NULL, 0, 0 };

        uint32_t nunits;

        CHECK(spec != NULL);
        nunits = scan_prelude(s, &decls);
        if (nunits < 9)
            fail("test_prelude: prelude/ holds %u units, want at least the nine",
                 (unsigned)nunits);
        /* A guard against a scanner regression silently checking nothing. */
        CHECK(decls.n >= 130);
        /* P14: a name declared in two prelude files is a defect. */
        for (size_t i = 0; i < decls.n; i++)
            for (size_t k = i + 1; k < decls.n; k++)
                if (strcmp(decls.v[i].name, decls.v[k].name) == 0 &&
                    strcmp(decls.v[i].unit, decls.v[k].unit) != 0)
                    fail("test_prelude: %s is declared in both %s and %s",
                         decls.v[i].name, decls.v[i].unit, decls.v[k].unit);
        if (spec)
            check_builtin_table(&decls, spec);
        free(decls.v);
        free(spec);
    }
    CHECK(wk_get(s, WK_COUNT) == NULL);
    CHECK(wk_get(s, (WkId)99) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
