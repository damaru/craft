#include "internal.h"

int sc_sig_take(int id)
{
    unsigned set;
    unsigned bits;
    int i;

    if (id < 0 || id >= SC_STDC_SIG_MAX)
        return -1;
    if (!sc_stdc_sig_watch_tab[id].used)
        return -1;
    set = sc_stdc_sig_watch_tab[id].set;
    bits = ((unsigned)sc_stdc_sig_pending_bits) & set;
    if (bits == 0)
        return -1;
    for (i = 0; i < SC_STDC_SIG_VARIANTS; i++) {
        if ((bits & (1u << i)) != 0) {
            sc_stdc_sig_pending_bits &= ~(1u << i);
            return i;
        }
    }
    return -1;
}
