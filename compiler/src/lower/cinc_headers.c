#include "lower/cinc_headers.h"

#include <stdlib.h>
#include <string.h>

#include "base/srcmap.h"
#include "sema/sema.h"

/* prelude/c99.craft carries the header of every declaration as a trailing
   `// header: <file>` comment (see the plan's requirement 5b/5d).  The
   whitelist is that comment set, so adding a declaration or a macro-only
   header to the table is enough to admit the header; emit_cinclude holds no
   second copy.  Prose that mentions the comment syntax is skipped because a
   real occurrence starts a line or follows whitespace. */
static struct {
    Sema *owner;
    const HirUnit *unit;
    char *key;
    CincHeaderSet set;
} cache;

static const CincHeaderSet empty;

static void drop(void) {
    for (uint32_t i = 0; i < cache.set.n; i++)
        free((void *)cache.set.v[i]);
    free(cache.set.v);
    free(cache.key);
    memset(&cache, 0, sizeof cache);
}

static bool seen(const CincHeaderSet *set, const char *name, size_t len) {
    for (uint32_t i = 0; i < set->n; i++)
        if (strlen(set->v[i]) == len && memcmp(set->v[i], name, len) == 0)
            return true;
    return false;
}

static void push(CincHeaderSet *set, const char *name, size_t len) {
    const char **grown;
    char *copy;

    if (len == 0 || len > 127 || seen(set, name, len))
        return;
    copy = malloc(len + 1);
    if (!copy)
        return;
    memcpy(copy, name, len);
    copy[len] = 0;
    grown = realloc((void *)set->v, (set->n + 1) * sizeof *grown);
    if (!grown) {
        free(copy);
        return;
    }
    set->v = grown;
    set->v[set->n++] = copy;
}

static void parse(Sema *s, const HirUnit *u, CincHeaderSet *set) {
    const char *txt;
    size_t len = 0, i;

    txt = srcmap_text(s->map, u->file, &len);
    if (!txt)
        return;
    for (i = 0; i + 10 <= len;) {
        size_t j, b;

        if (memcmp(txt + i, "// header:", 10) != 0) {
            i++;
            continue;
        }
        if (i > 0 && txt[i - 1] != '\n' && txt[i - 1] != ' ' &&
            txt[i - 1] != '\t') {
            i++;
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
        push(set, txt + b, j - b);
        i = j < len ? j : len;
    }
}

static Module *c99_module(Sema *s) {
    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->rel && strcmp(s->mods[i]->rel, "c99.craft") == 0 &&
            s->mods[i]->provided)
            return s->mods[i];
    return NULL;
}

const CincHeaderSet *cinc_headers(Sema *s) {
    Module *m;
    const char *path;

    if (!s)
        return &empty;
    m = c99_module(s);
    if (!m || !m->unit)
        return &empty;
    path = srcmap_path(s->map, m->unit->file);
    if (cache.owner == s && cache.unit == m->unit && cache.key &&
        path && strcmp(cache.key, path) == 0)
        return &cache.set;
    drop();
    cache.owner = s;
    cache.unit = m->unit;
    if (path) {
        size_t n = strlen(path);

        cache.key = malloc(n + 1);
        if (cache.key)
            memcpy(cache.key, path, n + 1);
    }
    parse(s, m->unit, &cache.set);
    return &cache.set;
}

bool cinc_header_supported(Sema *s, const char *name) {
    const CincHeaderSet *set = cinc_headers(s);
    size_t len;

    if (!name)
        return false;
    len = strlen(name);
    for (uint32_t i = 0; i < set->n; i++)
        if (strlen(set->v[i]) == len && memcmp(set->v[i], name, len) == 0)
            return true;
    return false;
}
