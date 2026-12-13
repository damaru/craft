#include "lower/cnames.h"

#include <string.h>

#define NS_INIT_CAP 32
#define NS_LOAD_NUM 3
#define NS_LOAD_DEN 4

struct NameSet {
    Arena *a;
    const char **slot;
    size_t cap, n;
};

/* C99 6.4.1 keywords, sorted by strcmp for the binary search below. */
static const char *const kw[] = {
    "_Bool", "_Complex", "_Imaginary", "auto", "break", "case", "char",
    "const", "continue", "default", "do", "double", "else", "enum",
    "extern", "float", "for", "goto", "if", "inline", "int", "long",
    "register", "restrict", "return", "short", "signed", "sizeof",
    "static", "struct", "switch", "typedef", "union", "unsigned", "void",
    "volatile", "while",
};

static bool is_kw(const char *id) {
    size_t lo = 0, hi = sizeof kw / sizeof kw[0];

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int c = strcmp(id, kw[mid]);

        if (c == 0)
            return true;
        if (c < 0)
            hi = mid;
        else
            lo = mid + 1;
    }
    return false;
}

static uint64_t ns_hash(const char *s) {
    uint64_t h = 1469598103934665603ULL;

    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211ULL;
    }
    return h;
}

static bool ns_has(const NameSet *s, const char *id) {
    size_t i, mask;

    if (s->cap == 0)
        return false;
    mask = s->cap - 1;
    for (i = (size_t)ns_hash(id) & mask; s->slot[i]; i = (i + 1) & mask)
        if (strcmp(s->slot[i], id) == 0)
            return true;
    return false;
}

static void ns_put(NameSet *s, const char *id) {
    size_t i, mask = s->cap - 1;

    for (i = (size_t)ns_hash(id) & mask; s->slot[i]; i = (i + 1) & mask)
        if (strcmp(s->slot[i], id) == 0)
            return;
    s->slot[i] = id;
    s->n++;
}

/* Rehash into a table twice as wide.  The old slots must be read from the
   array that held them: the fresh array is zeroed, so probing it instead
   (as this used to) dropped every name already interned. */
static void ns_grow(NameSet *s) {
    size_t old = s->cap, i;
    const char **old_slot = s->slot;

    s->cap = old ? old * 2 : NS_INIT_CAP;
    s->slot = arena_alloc(s->a, s->cap * sizeof *s->slot);
    s->n = 0;
    for (i = 0; i < old; i++)
        if (old_slot[i])
            ns_put(s, old_slot[i]);
}

NameSet *nameset_new(Arena *a) {
    NameSet *s = arena_alloc(a, sizeof *s);

    s->a = a;
    return s;
}

void nameset_add(NameSet *s, const char *id) {
    if (ns_has(s, id))
        return;
    if ((s->n + 1) * NS_LOAD_DEN > s->cap * NS_LOAD_NUM)
        ns_grow(s);
    ns_put(s, arena_strndup(s->a, id, strlen(id)));
}

bool cname_reserved(const char *id) {
    size_t i;

    if (is_kw(id))
        return true;
    if (id[0] == '_' && (id[1] == '_' || (id[1] >= 'A' && id[1] <= 'Z')))
        return true;
    if (strncmp(id, "sc_", 3) == 0)
        return true;
    for (i = 0; cnames_std_always[i]; i++)
        if (strcmp(id, cnames_std_always[i]) == 0)
            return true;
    return false;
}

const char *cname_escape(Arena *a, const char *id, const NameSet *hdr) {
    size_t n;
    char *p;

    if (!cname_reserved(id) && !(hdr && ns_has(hdr, id)))
        return id;
    n = strlen(id);
    p = arena_alloc(a, 4 + n + 1);
    memcpy(p, "sc_X", 4);
    memcpy(p + 4, id, n + 1);
    return p;
}
