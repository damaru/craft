#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* b32: the builtins of spec/language.md §13.1 must be prelude names.  Read
   the table from the repository (SAFEC_REPO, exported by the Makefile) rather
   than hard-coding it, so a new row surfaces here. */
static char *read_repo_file(const char *rel) {
    const char *repo = getenv("SAFEC_REPO");
    char path[4096];
    FILE *f;
    long len;
    char *buf;

    if (repo && *repo)
        snprintf(path, sizeof path, "%s/%s", repo, rel);
    else
        snprintf(path, sizeof path, "../%s", rel);
    f = fopen(path, "rb");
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

/* Walk the first table of §13.1.  Each name cell is `code`, possibly several
   separated by commas.  An entry with a receiver (`gc.new`) or a field
   (`.len`) is not a name in the prelude scope: `gc` is M4 P03's constructor
   and `.len` is a field, so both are skipped here. */
static void check_builtin_table(Sema *s, char *spec) {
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
        char name[64];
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
                CHECK(scope_member(prelude_scope(s),
                                   intern(s->in, name, strlen(name))) != NULL);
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

    CHECK(wk_get(s, WK_OPTION) != NULL);
    CHECK_EQ_STR(intern_str(s->in, wk_get(s, WK_RESULT)->name, NULL), "Result");
    {
        char *spec = read_repo_file("spec/language.md");

        CHECK(spec != NULL);
        if (spec) {
            if (prelude_load(s) > 0) {
                CHECK(scope_member(prelude_scope(s), intern(s->in, "Option", 6)) != NULL);
                CHECK(scope_member(prelude_scope(s), intern(s->in, "Result", 6)) != NULL);
                CHECK(wk_get(s, WK_OPTION) != NULL);
                check_builtin_table(s, spec);
            }
            free(spec);
        }
    }
    CHECK(wk_get(s, WK_COUNT) == NULL);
    CHECK(wk_get(s, (WkId)99) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
