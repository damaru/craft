#include <errno.h>
#include <signal.h>
#include <unistd.h>

#include "internal.h"

int sc_sig_raise(int sig)
{
    int num;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = sc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (sig <= 1) {
        if (raise(num) != 0)
            return sc_errmap(errno);
    } else {
        if (kill(getpid(), num) != 0)
            return sc_errmap(errno);
    }
    return SC_OK;
}
