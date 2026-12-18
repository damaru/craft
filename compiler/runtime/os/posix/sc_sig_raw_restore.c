#include <errno.h>
#include <signal.h>
#include <string.h>

#include "internal.h"

int sc_sig_raw_restore(int sig, void *prev)
{
    struct sigaction sa;
    union {
        void (*fn)(int);
        void *p;
    } u;
    int num;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = sc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (!sc_sig_tab_is_raw(sig))
        return -SC_E_INVAL;
    u.p = prev;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = u.fn;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(num, &sa, NULL) != 0)
        return sc_errmap(errno);
    (void)sc_sig_tab_raw_release(sig);
    return SC_OK;
}
