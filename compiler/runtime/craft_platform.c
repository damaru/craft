#include "craft_platform.h"

#include <errno.h>

/* Read and write the calling thread's `errno`.  `errno` is a macro that may
   expand to an lvalue or to a function call, so it has to be evaluated here
   in C (spec/lib/error.md, spec/language.md §13.4). */
int sc_errno_get(void)
{
    return errno;
}

void sc_errno_set(int v)
{
    errno = v;
}
