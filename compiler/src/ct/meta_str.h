#ifndef SC_CT_META_STR_H
#define SC_CT_META_STR_H

#include "base.h"

/* std/meta §5.7: concat, to_text, to_hex, bytes, from_bytes, ident.
 *
 * Value model (value.h): a str is CV_STR, its bytes arena-owned and never
 * NUL-terminated as part of the value.  bytes(s) builds a fresh CV_ARRAY of
 * u8 values (no aliasing: the elements are value copies).  from_bytes builds
 * a fresh CV_STR buffer (a copy of the bytes it was given; the result does
 * not alias the argument).  ident builds a CV_TOKEN of category PC_IDENT
 * with a synthetic TK_IDENT token and no source text, so the grammar's splice
 * can bind it and the hygiene pass treats it as a spliced name.
 *
 * Fuel (meta.md §5.7): one step per call plus one per 64 bytes of the string
 * built or read, rounded up.  bytes and from_bytes pay for the input length;
 * concat pays for the joined length; to_text/to_hex/ident for the result. */

void ct_register_meta_str(void);

#endif
