#include <signal.h>
#include <stddef.h>
#include <string.h>

#include "internal.h"

struct sc_stdc_sig_watch sc_stdc_sig_watch_tab[SC_STDC_SIG_MAX];
volatile unsigned sc_stdc_sig_pending_bits;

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

static void sc_stdc_sig_handler(int signo)
{
    unsigned bit = 0;

    if (signo == SIGINT)
        bit = 1u << 0;
    else if (signo == SIGTERM)
        bit = 1u << 1;
    if (bit == 0)
        return;
    sc_stdc_sig_pending_bits |= bit;
    /* C99 signal() may reset the disposition to SIG_DFL; rearm it.  Calling
       signal() with the delivered signal is allowed in a handler. */
    (void)signal(signo, sc_stdc_sig_handler);
}

int sc_sig_watch(unsigned set, int *id)
{
    unsigned valid = (1u << SC_STDC_SIG_VARIANTS) - 1u;
    int slot = -1;
    int i;

    if (id == NULL)
        return -SC_E_INVAL;
    if (set == 0 || (set & ~valid) != 0)
        return -SC_E_INVAL;
    if ((set & ~SC_STDC_SIG_SUPPORTED) != 0)
        return -SC_E_UNSUPPORTED;
    for (i = 0; i < SC_STDC_SIG_MAX; i++) {
        if (sc_stdc_sig_watch_tab[i].used &&
            (sc_stdc_sig_watch_tab[i].set & set) != 0)
            return -SC_E_EXISTS;
    }
    for (i = 0; i < SC_STDC_SIG_MAX; i++) {
        if (!sc_stdc_sig_watch_tab[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0)
        return -SC_E_NOMEM;

    memset(&sc_stdc_sig_watch_tab[slot], 0,
           sizeof sc_stdc_sig_watch_tab[slot]);
    sc_stdc_sig_pending_bits &= ~set;

    for (i = 0; i < SC_STDC_SIG_VARIANTS; i++) {
        sc_stdc_sighandler prev;
        int num;

        if ((set & (1u << i)) == 0)
            continue;
        num = sc_stdc_sig_num(i);
        if (num == 0) {
            int j;

            for (j = 0; j < i; j++) {
                if (sc_stdc_sig_watch_tab[slot].has_prev[j])
                    (void)signal(sc_stdc_sig_num(j),
                                 sc_stdc_sig_watch_tab[slot].prev[j]);
            }
            memset(&sc_stdc_sig_watch_tab[slot], 0,
                   sizeof sc_stdc_sig_watch_tab[slot]);
            return -SC_E_UNSUPPORTED;
        }
        prev = signal(num, sc_stdc_sig_handler);
        if (prev == SIG_ERR) {
            int j;

            for (j = 0; j < i; j++) {
                if (sc_stdc_sig_watch_tab[slot].has_prev[j])
                    (void)signal(sc_stdc_sig_num(j),
                                 sc_stdc_sig_watch_tab[slot].prev[j]);
            }
            memset(&sc_stdc_sig_watch_tab[slot], 0,
                   sizeof sc_stdc_sig_watch_tab[slot]);
            return -SC_E_OTHER;
        }
        sc_stdc_sig_watch_tab[slot].prev[i] = prev;
        sc_stdc_sig_watch_tab[slot].has_prev[i] = 1;
    }

    sc_stdc_sig_watch_tab[slot].set = set;
    sc_stdc_sig_watch_tab[slot].used = 1;
    *id = slot;
    return SC_OK;
}
