#ifndef SC_DRIVER_HDR_EMIT_H
#define SC_DRIVER_HDR_EMIT_H

#include <stdio.h>

#include "base.h"

/* Deterministic C99/C++ FFI header generator for `craft build --emit-lib`
 * (spec/language.md §14.4, link Req 32). */

typedef struct HdrFnProto {
    const char *ret_c;
    const char *cname;
    const char *params_c; /* e.g. "int32_t a, int32_t b" or "void" */
} HdrFnProto;

typedef struct HdrSpec {
    const char *guard;      /* include guard macro, e.g. "MYLIB_H" */
    const char *const *decls; /* topological C typedefs/structs/enums */
    size_t ndecls;
    const HdrFnProto *fns;
    size_t nfns;
} HdrSpec;

int hdr_emit_stream(const HdrSpec *spec, FILE *out);
int hdr_emit_file(const HdrSpec *spec, const char *out_path);

#endif
