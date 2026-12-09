#ifndef SC_LOWER_CNAMES_H
#define SC_LOWER_CNAMES_H

#include "base.h"
#include "base/arena.h"

typedef struct NameSet NameSet;   /* extent private to cnames.c */

bool cname_reserved(const char *id);                         /* keyword, reserved, sc_ prefix, header macro or file-scope name */
const char *cname_escape(Arena *a, const char *id, const NameSet *hdr);   /* "int" -> "sc_Xint" */
NameSet *nameset_new(Arena *a);
void nameset_add(NameSet *s, const char *id);
extern const char *const cnames_std_always[];                /* identifiers of stdint.h stdbool.h stddef.h stdlib.h the output always includes */

#endif
