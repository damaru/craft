#ifndef SC_TRAPFMT_H
#define SC_TRAPFMT_H

#include <stddef.h>
#include <stdint.h>

/* Internal to libsafec's trap archive: compose trap report lines without
   allocation.  All writers return the number of bytes stored in buf. */

/* "FILE:LINE:COL: trap: TEXT", followed by ": " and the escaped MSG when msg
   is non-NULL.  Message bytes are escaped per Q160 and truncated at 1024
   bytes with "...". */
size_t trapfmt_line(uint8_t *buf, size_t cap, const char *file, unsigned line,
                    unsigned col, const char *text, const uint8_t *msg, size_t msglen);

/* Decimal rendering of an unsigned magnitude, optionally signed. */
size_t trapfmt_u64(uint8_t *buf, size_t cap, uint64_t v);
size_t trapfmt_val(uint8_t *buf, size_t cap, uint64_t mag, int neg);

#endif
