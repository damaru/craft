#ifndef SC_DRIVER_BINDTAB_H
#define SC_DRIVER_BINDTAB_H

#include "base.h"

/* link binding descriptor table (spec/bindings.md §1.6, §2.4, §4, §5). */

typedef enum BindKind {
    BK_GC = 0,
    BK_THREAD,
    BK_OS,
    BK_MATH
} BindKind;

typedef struct BindDesc {
    BindKind kind;
    const char *name;
    const char *archives[3]; /* link order, NULL-terminated */
    const char *libs[2];     /* extra system libs (-lpthread, -lgc, -lm) */
    const char *pins[2];     /* symbols to pin with -Wl,-u when paired */
    const char *conf_dir;    /* runtime/... dir holding craft_*_conf.h */
} BindDesc;

const BindDesc *bindtab_find(BindKind k, const char *name);
const BindDesc *bindtab_none_stubs(void);

#endif
