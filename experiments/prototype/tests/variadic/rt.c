/* Test harness: a C variadic function that the SafeC test programs call. */
#include <stdarg.h>
#include <stdint.h>

int32_t sum_ints(int32_t n, ...)
{
    va_list ap;
    int32_t s = 0;

    va_start(ap, n);
    for (int32_t i = 0; i < n; i++)
        s += va_arg(ap, int32_t);
    va_end(ap);
    return s;
}
