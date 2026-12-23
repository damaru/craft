#ifndef SC_TOOLS_FMT_H
#define SC_TOOLS_FMT_H

#include "base.h"

/* Format Craft source text with the canonical 4-space style. Returns a
   malloc-owned buffer and its length, or NULL with a malloc-owned message in
   *err. The formatter is token based and preserves every comment/literal in
   source order; it never changes identifiers or expression tokens. */
char *craft_fmt_source(const char *path, const char *src, size_t len,
                       size_t *out_len, char **err);

#endif
