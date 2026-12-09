#include "sci_doc.h"

#include <string.h>

/* Registered sections, owned for the lifetime of the process.  A milestone
   registers its sections once, before any sema is built (decision R4-3). */
#define IFACE_MAX_KINDS 64

static IfaceKind kinds[IFACE_MAX_KINDS];
static size_t nkinds;

static const char *bare(const char *s) {
    return (s && s[0] == '@') ? s + 1 : s;
}

static char *dupstr(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

int iface_register_kind(const char *section, IfaceWriteFn write, IfaceReadFn read) {
    const char *name = bare(section);
    size_t i;

    if (!name || !*name)
        return -1;
    for (i = 0; i < nkinds; i++)
        if (strcmp(kinds[i].name, name) == 0)
            return -1;
    if (nkinds == IFACE_MAX_KINDS)
        return -1;
    kinds[nkinds].name = dupstr(name);
    kinds[nkinds].write = write;
    kinds[nkinds].read = read;
    nkinds++;
    return 0;
}

size_t iface_kind_count(void) {
    return nkinds;
}

const IfaceKind *iface_kind_at(size_t i) {
    return i < nkinds ? &kinds[i] : NULL;
}

const IfaceKind *iface_kind_find(const char *name) {
    const char *n = bare(name);
    size_t i;

    if (!n)
        return NULL;
    for (i = 0; i < nkinds; i++)
        if (strcmp(kinds[i].name, n) == 0)
            return &kinds[i];
    return NULL;
}
