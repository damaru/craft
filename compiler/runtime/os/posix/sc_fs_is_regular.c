#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_is_regular(sc_handle_t h)
{
    struct stat st;
    int saved = errno;
    int r;

    if (h < 0) {
        errno = EBADF;
        return 0;
    }
    r = fstat(SC_OS_FD(h), &st);
    if (r != 0) {
        int e = errno;

        errno = e;
        return 0;
    }
    errno = saved;
    return S_ISREG(st.st_mode) ? 1 : 0;
}
