#include <signal.h>
#include <string.h>

#include "internal.h"

static int sc_stdc_sig_num(int variant)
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

void sc_sig_unwatch(int id)
{
    unsigned set;
    int i;

    if (id < 0 || id >= SC_STDC_SIG_MAX)
        return;
    if (!sc_stdc_sig_watch_tab[id].used)
        return;
    set = sc_stdc_sig_watch_tab[id].set;
    for (i = 0; i < SC_STDC_SIG_VARIANTS; i++) {
        if ((set & (1u << i)) != 0 && sc_stdc_sig_watch_tab[id].has_prev[i]) {
            int num = sc_stdc_sig_num(i);

            if (num != 0)
                (void)signal(num, sc_stdc_sig_watch_tab[id].prev[i]);
        }
    }
    sc_stdc_sig_pending_bits &= ~set;
    memset(&sc_stdc_sig_watch_tab[id], 0, sizeof sc_stdc_sig_watch_tab[id]);
}
