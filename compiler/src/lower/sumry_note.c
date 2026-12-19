#include "lower/emit_int.h"

#include <string.h>

/* c29: per-function summary notes.  The Summary itself is owned by the
   driver (driver/sumry.h); this file only feeds it as the emitter walks a
   body: the function being emitted, its direct leaf capabilities and the C
   names it calls. */

static Summary *sum_of(Emit *e) {
    if (!e)
        return NULL;
    if (!e->sum && e->a)
        e->sum = summary_new(e->a);
    return e->sum;
}

void sumry_note_start(Emit *e, const char *cname) {
    Summary *s = sum_of(e);

    if (s && cname && *cname)
        summary_fn(s, cname);
}

void sumry_note_cap(Emit *e, Cap c) {
    Summary *s = sum_of(e);

    if (s && (unsigned)c < (unsigned)CAP_COUNT)
        summary_use(s, c);
}

void sumry_note_call(Emit *e, const char *callee) {
    Summary *s = sum_of(e);
    Cap c;

    if (!s || !callee || !*callee)
        return;
    c = summary_leaf_cap(callee);
    if (c != CAP_COUNT) {
        summary_use(s, c);
        return;
    }
    summary_call(s, callee);
}

void sumry_note_foreign(Emit *e, const char *cname) {
    /* A foreign call is a leaf: its capability comes from the leaf table;
       an unclassified foreign name is still a call edge so link checks see
       it. */
    sumry_note_call(e, cname);
}
