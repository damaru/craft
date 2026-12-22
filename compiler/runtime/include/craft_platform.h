#ifndef SC_CRAFT_PLATFORM_H
#define SC_CRAFT_PLATFORM_H

#include "craft_base.h"

void sc_platform_trap(const uint8_t *msg, size_t len);
SC_NORETURN void sc_platform_abort(void);
SC_NORETURN void sc_platform_exit(int code);
int sc_platform_entropy(uint8_t *buf, size_t n);
int sc_errno_get(void);
void sc_errno_set(int v);
int sc_ct_eq(const uint8_t *a, const uint8_t *b, size_t n);

#endif
