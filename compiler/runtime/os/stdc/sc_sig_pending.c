#include "internal.h"

unsigned sc_sig_pending(int id)
{
    unsigned set;

    if (id < 0 || id >= SC_STDC_SIG_MAX)
        return 0;
    if (!sc_stdc_sig_watch_tab[id].used)
        return 0;
    set = sc_stdc_sig_watch_tab[id].set;
    return ((unsigned)sc_stdc_sig_pending_bits) & set;
}
