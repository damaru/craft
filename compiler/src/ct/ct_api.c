#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"

int ct_splice_source(Sema *s, const char *text, int cat, Pos at, CtVal *out) {
    (void)s;
    (void)text;
    (void)cat;
    (void)at;
    (void)out;
    return 1;                                   /* implemented with the expansion pass (d19) */
}

Sym ct_gensym(Sema *s, const char *hint) {
    static uint32_t serial;
    char buf[128];

    snprintf(buf, sizeof buf, "%s$%u", hint ? hint : "g", ++serial);
    return intern(s->in, buf, strlen(buf));
}
