#include <signal.h>

#include "internal.h"

static int stdc_sig_num(int variant)
{
    switch (variant) {
    case 0:
        return SIGINT;
    case 1:
        return SIGTERM;
    default:
        return 0;
    }
}

int sc_sig_raise(int sig)
{
    int num;

    if (sig < 0 || sig >= SC_STDC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = stdc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (raise(num) != 0)
        return -SC_E_OTHER;
    return SC_OK;
}
