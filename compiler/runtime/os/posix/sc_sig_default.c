#include <errno.h>
#include <signal.h>
#include <string.h>

#include "internal.h"

int sc_sig_default(int sig)
{
    struct sigaction sa;
    int num;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    num = sc_sig_num(sig);
    if (num == 0)
        return -SC_E_UNSUPPORTED;
    if (sc_sig_tab_is_watched(sig) || sc_sig_tab_is_raw(sig))
        return -SC_E_EXISTS;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(num, &sa, NULL) != 0)
        return sc_errmap(errno);
    return SC_OK;
}
