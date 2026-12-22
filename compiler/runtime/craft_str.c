#include "craft_str.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NDEBUG
static void bad_cstr(const char *msg)
{
    fprintf(stderr, "craft trap: %s at craft_str.c:0:0\n", msg);
    fflush(stderr);
    abort();
}
#endif

sc_str sc_str_from_c(const char *s)
{
    sc_str r;

    r.ptr = s;
    r.len = s ? strlen(s) : 0;
    return r;
}

const char *sc_cstr(sc_str s)
{
#ifndef NDEBUG
    if (s.ptr == NULL)
        bad_cstr("sc_cstr of a null string");
    if (s.ptr[s.len] != '\0')
        bad_cstr("string is not NUL-terminated at its length");
#endif
    return s.ptr;
}

int sc_str_eq(sc_str a, sc_str b)
{
    if (a.len != b.len)
        return 0;
    if (a.len == 0)
        return 1;
    return memcmp(a.ptr, b.ptr, a.len) == 0;
}

sc_str sc_str_lit(const char *bytes, size_t len)
{
    sc_str r;

    r.ptr = bytes;
    r.len = len;
    return r;
}

