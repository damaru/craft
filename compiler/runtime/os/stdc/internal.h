#ifndef SC_OS_STDC_INTERNAL_H
#define SC_OS_STDC_INTERNAL_H

/* Internal declarations shared by the stdc (C99-only OS profile) sources.
   Like the posix header this never leaks into generated code or public
   headers; the stdc profile includes no platform headers here. */

#include <stddef.h>
#include <stdint.h>

#include "craft_os.h"
#include "craft_thread.h"

/* Polling slice for the stdc profile's signal polling and cancellation
   fallback (bindings.md section 3.4, modules-and-tooling.md section 5;
   target field poll_interval_ms, default 10 ms). */
#ifndef SC_OS_POLL_INTERVAL_MS
#define SC_OS_POLL_INTERVAL_MS 10u
#endif

/* ---- startup arguments (s29) ---- */

/* sc_os_init stores argc/argv verbatim; they live for the whole program. */
extern int sc_os_int_argc;
extern char **sc_os_int_argv;

/* ---- signal table (s30) ---- */

/* Variant indices follow std/os Signal: 0 Interrupt (SIGINT), 1 Terminate
   (SIGTERM).  The stdc profile has HAS_SIGNALS_POSIX == 0, so the remaining
   variants 2..8 are unsupported (watch returns -SC_E_UNSUPPORTED). */
#define SC_STDC_SIG_VARIANTS 9
#define SC_STDC_SIG_MAX 16
#define SC_STDC_SIG_SUPPORTED 0x3u

typedef void (*sc_stdc_sighandler)(int);

/* One live watch per slot, indexed by the public Signals id.  A signal may
   be watched by at most one entry; prev/has_prev record the disposition that
   sc_sig_unwatch restores. */
struct sc_stdc_sig_watch {
    unsigned set; /* watched variant bitset */
    int used;
    sc_stdc_sighandler prev[SC_STDC_SIG_VARIANTS];
    int has_prev[SC_STDC_SIG_VARIANTS];
};

extern struct sc_stdc_sig_watch sc_stdc_sig_watch_tab[SC_STDC_SIG_MAX];

/* Pending variant bitset: bit i is set by the installed handler when variant
   i is delivered and cleared by sc_sig_take.  Delivery is coalescing. */
extern volatile unsigned sc_stdc_sig_pending_bits;

/* Raw handler occupancy (sc_sig_raw_install/raw_restore): bit i is set while
   variant i has a live raw handler. */
extern unsigned sc_stdc_sig_raw_bits;

/* Nonzero when any live watch covers a signal in set. */
static inline int sc_stdc_sig_watched(unsigned set)
{
    int i;

    for (i = 0; i < SC_STDC_SIG_MAX; i++) {
        if (sc_stdc_sig_watch_tab[i].used &&
            (sc_stdc_sig_watch_tab[i].set & set) != 0)
            return 1;
    }
    return 0;
}

#endif
