#include <stdint.h>
#include <stdio.h>

/* Runtime for the M4 tests: the SafeC programs call print_i32 as a foreign function. */
void print_i32(int32_t x)
{
    printf("%d\n", (int)x);
}

/* Runtime for the typed print example: a NUL-terminated byte string. */
void print_str(const uint8_t *s)
{
    printf("%s\n", (const char *)s);
}
