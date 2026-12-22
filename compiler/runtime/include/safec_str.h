#ifndef SC_SAFEC_STR_H
#define SC_SAFEC_STR_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The fat string.  Its layout must match what layout_type emits for TY_STR:
   { pointer, usize }, i.e. layout_pair(LP_PTR, LP_USIZE). */
typedef struct sc_str {
    const char *ptr;
    size_t len;
} sc_str;

/* Wraps a NUL-terminated C string; computes the length at the FFI boundary. */
sc_str sc_str_from_c(const char *s);

/* Returns the pointer.  In a debug build (NDEBUG unset) it requires a
   NUL-terminated buffer so an unterminated slice is caught, not over-read. */
const char *sc_cstr(sc_str s);

int sc_str_eq(sc_str a, sc_str b);

/* Builds a string from a byte array and an explicit length, for literals that
   carry embedded NULs or that are not NUL-terminated. */
sc_str sc_str_lit(const char *bytes, size_t len);

#ifdef __cplusplus
}
#endif

#endif
