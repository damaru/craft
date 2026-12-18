#include <errno.h>

#include "internal.h"

int sc_errmap(int err)
{
    switch (err) {
    case 0:
        return SC_OK;
#ifdef ENOENT
    case ENOENT:
        return -SC_E_NOTFOUND;
#endif
#ifdef ESRCH
    case ESRCH:
        return -SC_E_NOTFOUND;
#endif
#ifdef EACCES
    case EACCES:
        return -SC_E_PERMISSION;
#endif
#ifdef EPERM
    case EPERM:
        return -SC_E_PERMISSION;
#endif
#ifdef EEXIST
    case EEXIST:
        return -SC_E_EXISTS;
#endif
#ifdef ENOTDIR
    case ENOTDIR:
        return -SC_E_NOTDIR;
#endif
#ifdef EISDIR
    case EISDIR:
        return -SC_E_ISDIR;
#endif
#ifdef ENOTEMPTY
    case ENOTEMPTY:
        return -SC_E_NOTEMPTY;
#endif
#ifdef EINVAL
    case EINVAL:
        return -SC_E_INVAL;
#endif
#ifdef ENAMETOOLONG
    case ENAMETOOLONG:
        return -SC_E_INVAL;
#endif
#ifdef EILSEQ
    case EILSEQ:
        return -SC_E_INVAL;
#endif
#ifdef EINTR
    case EINTR:
        return -SC_E_INTR;
#endif
#ifdef EAGAIN
    case EAGAIN:
        return -SC_E_AGAIN;
#endif
#if defined(EWOULDBLOCK) && (!defined(EAGAIN) || EWOULDBLOCK != EAGAIN)
    case EWOULDBLOCK:
        return -SC_E_AGAIN;
#endif
#ifdef EINPROGRESS
    case EINPROGRESS:
        return -SC_E_AGAIN;
#endif
#ifdef ETIMEDOUT
    case ETIMEDOUT:
        return -SC_E_TIMEDOUT;
#endif
#ifdef EPIPE
    case EPIPE:
        return -SC_E_PIPE;
#endif
#ifdef ECONNREFUSED
    case ECONNREFUSED:
        return -SC_E_CONNREFUSED;
#endif
#ifdef ECONNRESET
    case ECONNRESET:
        return -SC_E_CONNRESET;
#endif
#ifdef ECONNABORTED
    case ECONNABORTED:
        return -SC_E_CONNRESET;
#endif
#ifdef EADDRINUSE
    case EADDRINUSE:
        return -SC_E_ADDRINUSE;
#endif
#ifdef EADDRNOTAVAIL
    case EADDRNOTAVAIL:
        return -SC_E_ADDRNOTAVAIL;
#endif
#ifdef ENOTSUP
    case ENOTSUP:
        return -SC_E_UNSUPPORTED;
#endif
#if defined(EOPNOTSUPP) && (!defined(ENOTSUP) || EOPNOTSUPP != ENOTSUP)
    case EOPNOTSUPP:
        return -SC_E_UNSUPPORTED;
#endif
#ifdef ENOSYS
    case ENOSYS:
        return -SC_E_UNSUPPORTED;
#endif
#ifdef ENOMEM
    case ENOMEM:
        return -SC_E_NOMEM;
#endif
#ifdef ECANCELED
    case ECANCELED:
        return -SC_E_CANCELLED;
#endif
    default:
        return -SC_E_OTHER;
    }
}
