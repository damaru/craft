#ifndef SC_CRAFT_BOUNDS_H
#define SC_CRAFT_BOUNDS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns idx when it is a valid index into a sequence of `len` elements and
   traps otherwise.  The location is passed through to the trap message. */
size_t sc_index_check(size_t idx, size_t len, const char *file, unsigned line,
                      unsigned col);

/* Checks a lo/hi/step range over `len` elements: lo <= hi <= len and step != 0.
   Traps on the first violated condition. */
void sc_slice_check(size_t lo, size_t hi, size_t step, size_t len,
                    const char *file, unsigned line, unsigned col);

#ifdef __cplusplus
}
#endif

#endif
