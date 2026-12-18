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

/* Escape and truncate a message per Q160: C0 bytes and DEL as lowercase
   \\xNN, at most the first 1024 bytes followed by "...".  Writes at most
   cap bytes and returns the number stored. */
size_t trapfmt_esc(uint8_t *dst, size_t cap, const uint8_t *src, size_t n);
size_t trapfmt_esc_str(uint8_t *dst, size_t cap, const char *s);

/* Decimal rendering of an unsigned magnitude, optionally signed. */
size_t trapfmt_u64(uint8_t *buf, size_t cap, uint64_t v);
size_t trapfmt_val(uint8_t *buf, size_t cap, uint64_t mag, int neg);

#endif
