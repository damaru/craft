#ifndef SC_CRAFT_PLATFORM_H
#define SC_CRAFT_PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

/* The calling thread's C `errno` (spec/lib/error.md, spec/bindings.md §1.4).
   C `errno` is a macro, so it cannot be named from the language; `std/error` calls
   these two wrappers instead. This header is not a binding header: it
   defines no capability macro and is always available. */
int sc_errno_get(void);
void sc_errno_set(int v);

#ifdef __cplusplus
}
#endif

#endif
