#include <errno.h>
#include <signal.h>
#include <string.h>

#include "internal.h"

int sc_sig_raw_install(int sig, void (*h)(int), void **prev)
{
    struct sigaction sa;
    struct sigaction old;
    union {
        void (*fn)(int);
        void *p;
    } u;
    int num;
    int r;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = sc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (h == NULL || prev == NULL)
        return -SC_E_INVAL;
    r = sc_sig_tab_raw_acquire(sig);
    if (r != SC_OK)
        return r;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = h;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(num, &sa, &old) != 0) {
        int e = errno;
        (void)sc_sig_tab_raw_release(sig);
        return sc_errmap(e);
    }
    u.fn = old.sa_handler;
    *prev = u.p;
    return SC_OK;
}
