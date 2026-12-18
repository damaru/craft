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

int sc_sig_raw_restore(int sig, void *prev)
{
    union {
        void (*fn)(int);
        void *p;
    } u;
    unsigned bit;
    int num;

    if (sig < 0 || sig >= SC_STDC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = stdc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    bit = 1u << (unsigned)sig;
    if ((sc_stdc_sig_raw_bits & bit) == 0)
        return -SC_E_INVAL;
    u.p = prev;
    if (signal(num, u.fn) == SIG_ERR)
        return -SC_E_OTHER;
    sc_stdc_sig_raw_bits &= ~bit;
    return SC_OK;
}
