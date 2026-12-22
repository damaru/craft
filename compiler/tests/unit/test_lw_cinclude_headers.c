#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdlib.h>
#include <unistd.h>

#include "base/diag.h"
#include "base/srcmap.h"
#include "lower/cinc_headers.h"
#include "sema/prelude.h"
#include "sema/interface.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/typeck.h"

/* n25: every header the C99 table names resolves through `cinclude`, and the
   supported set is derived from that table's `// header:` comments rather
   than from a second list.  The expectations here are parsed from the same
   c99.craft the compiler loaded, so a new table entry is covered automatically. */

#define MAXH 32

typedef struct Hdr {
    char name[64];
    char first[128];
    bool has;
} Hdr;

static Hdr hdrs[MAXH];
static uint32_t nh;

static bool ident(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

/* The declaration name on a line, "printf" for `... fn printf(...)` and
   "FILE" for `type FILE;`.  Empty on a marker-only line. */
static void decl_name(const char *txt, size_t ls, size_t ce,
                      char *out, size_t cap) {
    size_t p, start = 0;
    bool found = false;

    out[0] = 0;
    for (p = ls; p < ce; p++) {
        if (p + 3 <= ce && memcmp(txt + p, "fn ", 3) == 0) {
            start = p + 3;
            found = true;
        } else if (p + 5 <= ce && memcmp(txt + p, "type ", 5) == 0) {
            start = p + 5;
            found = true;
        }
    }
    if (!found)
        return;
    p = start;
    while (p < ce && (txt[p] == ' ' || txt[p] == '\t'))
        p++;
    {
        size_t k = 0;

        while (p < ce && ident((unsigned char)txt[p]) && k + 1 < cap)
            out[k++] = txt[p++];
        out[k] = 0;
    }
}

static Hdr *slot(const char *name, size_t len) {
    for (uint32_t i = 0; i < nh; i++)
        if (strlen(hdrs[i].name) == len && memcmp(hdrs[i].name, name, len) == 0)
            return &hdrs[i];
    if (nh == MAXH)
        return NULL;
    memset(&hdrs[nh], 0, sizeof hdrs[nh]);
    memcpy(hdrs[nh].name, name, len);
    hdrs[nh].name[len] = 0;
    return &hdrs[nh++];
}

static void parse_table(const char *txt, size_t len) {
    size_t i;

    for (i = 0; i + 10 <= len;) {
        size_t j, b, ls, e;
        char dname[128];
        Hdr *h;

        if (memcmp(txt + i, "// header:", 10) != 0) {
            i++;
            continue;
        }
        if (i > 0 && txt[i - 1] != '\n' && txt[i - 1] != ' ' &&
            txt[i - 1] != '\t') {
            i++;                    /* prose quoting the comment syntax */
            continue;
        }
        j = i + 10;
        while (j < len && (txt[j] == ' ' || txt[j] == '\t'))
            j++;
        if (j < len && (txt[j] == '<' || txt[j] == '"')) {
            char close = txt[j] == '<' ? '>' : '"';

            j++;
            b = j;
            while (j < len && txt[j] != close)
                j++;
        } else {
            b = j;
            while (j < len && txt[j] != ' ' && txt[j] != '\t' &&
                   txt[j] != '\n' && txt[j] != '\r')
                j++;
        }
        h = b < j ? slot(txt + b, j - b) : NULL;
        if (h) {
            e = i;
            while (e < len && txt[e] != '\n')
                e++;
            ls = i;
            while (ls > 0 && txt[ls - 1] != '\n')
                ls--;
            decl_name(txt, ls, i, dname, sizeof dname);
            if (dname[0] && !h->has && strlen(dname) < sizeof h->first) {
                strcpy(h->first, dname);
                h->has = true;
            }
        }
        i = j < len ? j : len;
    }
}

static HirUnit *load_source(Sema *s, const char *src) {
    char path[] = "/tmp/sc_cinchdr_XXXXXX";
    int fd = mkstemp(path);
    FILE *f;
    HirUnit *u;

    if (fd < 0)
        return NULL;
    f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        unlink(path);
        return NULL;
    }
    fwrite(src, 1, strlen(src), f);
    fclose(f);
    u = sema_load_main(s, path);
    unlink(path);
    return u;
}

static const char *foreign_name(uint32_t self) {
    for (uint32_t i = 0; i < nh; i++)
        if (i != self && hdrs[i].has)
            return hdrs[i].first;
    return NULL;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    Module *c99 = NULL;
    const CincHeaderSet *set;
    const char *txt;
    size_t len = 0;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    if (!prelude_load(s)) {
        sema_free(s);
        return 0;                    /* no source tree: nothing to test */
    }
    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->rel && strcmp(s->mods[i]->rel, "c99.craft") == 0 &&
            s->mods[i]->provided)
            c99 = s->mods[i];
    CHECK(c99 != NULL);
    if (!c99) {
        sema_free(s);
        TEST_MAIN_END()
    }
    txt = srcmap_text(s->map, c99->unit->file, &len);
    CHECK(txt != NULL);
    if (!txt) {
        sema_free(s);
        TEST_MAIN_END()
    }
    parse_table(txt, len);
    CHECK_EQ_INT(nh, 9);             /* the nine header names in the table */

    set = cinc_headers(s);
    CHECK_EQ_INT(set->n, nh);
    for (uint32_t i = 0; i < nh; i++)
        CHECK(cinc_header_supported(s, hdrs[i].name));
    CHECK(!cinc_header_supported(s, "unistd.h"));

    for (uint32_t i = 0; i < nh; i++) {
        char src[8192];
        HirUnit *u;
        HirDef *alias;
        Module *m;
        size_t before = diags_count(s->diags, SEV_ERROR);
        const char *foreign = foreign_name(i);

        snprintf(src, sizeof src,
                 "use io = cinclude(\"%s\");\n"
                 "fn main() -> i32 { return 0; }\n", hdrs[i].name);
        u = load_source(s, src);
        CHECK(u != NULL);
        if (!u)
            continue;
        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT(sema_check_unit(s, u), 0);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), before);
        alias = scope_member(u->scope, intern(s->in, "io", 2));
        CHECK(alias != NULL);
        if (!alias)
            continue;
        CHECK_EQ_INT(alias->kind, DK_MODULE);
        m = alias->as.mod.mod;
        CHECK(m != NULL);
        if (!m || !m->exp)
            continue;
        CHECK_EQ_STR(m->rel, hdrs[i].name);
        if (hdrs[i].has) {
            /* a name the table gives this header resolves through the alias */
            CHECK(scope_member(m->exp->pub,
                               intern(s->in, hdrs[i].first,
                                      strlen(hdrs[i].first))) != NULL);
        } else if (strcmp(hdrs[i].name, "limits.h") == 0) {
            /* ISS-729 (TI-31): limits.h macro constants are probed from the C
               preprocessor and exported through the alias. */
            CHECK(m->exp->pub->n > 0);
            CHECK(scope_member(m->exp->pub, intern(s->in, "INT_MAX", 7)) != NULL);
            CHECK(scope_member(m->exp->pub, intern(s->in, "CHAR_BIT", 8)) != NULL);
        } else {
            /* macro-only header: it declares nothing to resolve */
            CHECK_EQ_INT(m->exp->pub->n, 0);
        }
        if (foreign) {
            /* a name from another header must not leak into this one */
            CHECK(scope_member(m->exp->pub,
                               intern(s->in, foreign, strlen(foreign))) == NULL);
        }
    }
    sema_free(s);
    TEST_MAIN_END()
}
