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

int sc_sig_default(int sig)
{
    int num;

    if (sig < 0 || sig >= SC_STDC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = stdc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (sc_stdc_sig_watched(1u << (unsigned)sig) ||
        (sc_stdc_sig_raw_bits & (1u << (unsigned)sig)) != 0)
        return -SC_E_EXISTS;
    if (signal(num, SIG_DFL) == SIG_ERR)
        return -SC_E_OTHER;
    return SC_OK;
}
