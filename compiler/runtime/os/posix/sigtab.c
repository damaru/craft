#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

#include "internal.h"

struct sc_sig_slot {
    int used;
    unsigned set;
    struct sigaction prev[SC_SIG_VARIANTS];
    int has_prev[SC_SIG_VARIANTS];
};

static struct sc_sig_slot sc_sig_tab[SC_SIG_MAX];
static unsigned sc_sig_watched;
static unsigned sc_sig_raw;
static volatile unsigned sc_sig_pending_bits;
static volatile int sc_sig_pipe_r = -1;
static volatile int sc_sig_pipe_w = -1;
static volatile int sc_sig_lock;

static void sc_sig_lock_acquire(void)
{
    while (__sync_lock_test_and_set(&sc_sig_lock, 1) != 0) {
        while (sc_sig_lock != 0) {
        }
    }
}

static void sc_sig_lock_release(void)
{
    __sync_lock_release(&sc_sig_lock);
}

static int sc_sig_fd_setup(int fd)
{
    int fl = fcntl(fd, F_GETFL, 0);
    int fdfl = fcntl(fd, F_GETFD, 0);

    if (fl < 0 || fdfl < 0)
        return -1;
    if (fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0)
        return -1;
    if (fcntl(fd, F_SETFD, fdfl | FD_CLOEXEC) < 0)
        return -1;
    return 0;
}

static void sc_sig_pipe_ensure(void)
{
    int p[2];

    if (sc_sig_pipe_r >= 0)
        return;
    if (pipe(p) != 0)
        return;
    if (sc_sig_fd_setup(p[0]) != 0 || sc_sig_fd_setup(p[1]) != 0) {
        (void)close(p[0]);
        (void)close(p[1]);
        return;
    }
    sc_sig_pipe_r = p[0];
    sc_sig_pipe_w = p[1];
}

static void sc_sig_handler(int signo)
{
    int variant = -1;
    int w;

    switch (signo) {
    case SIGINT:
        variant = 0;
        break;
    case SIGTERM:
        variant = 1;
        break;
    case SIGHUP:
        variant = 2;
        break;
    case SIGQUIT:
        variant = 3;
        break;
    case SIGUSR1:
        variant = 4;
        break;
    case SIGUSR2:
        variant = 5;
        break;
    case SIGALRM:
        variant = 6;
        break;
#ifdef SIGWINCH
    case SIGWINCH:
        variant = 7;
        break;
#endif
    case SIGPIPE:
        variant = 8;
        break;
    default:
        break;
    }
    if (variant < 0)
        return;
    (void)__sync_fetch_and_or(&sc_sig_pending_bits, 1u << variant);
    w = sc_sig_pipe_w;
    if (w >= 0) {
        char byte = 1;
        ssize_t r = write(w, &byte, 1);
        (void)r;
    }
}

int sc_sig_num(int sig)
{
    switch (sig) {
    case 0:
        return SIGINT;
    case 1:
        return SIGTERM;
    case 2:
        return SIGHUP;
    case 3:
        return SIGQUIT;
    case 4:
        return SIGUSR1;
    case 5:
        return SIGUSR2;
    case 6:
        return SIGALRM;
    case 7:
#ifdef SIGWINCH
        return SIGWINCH;
#else
        return 0;
#endif
    case 8:
        return SIGPIPE;
    default:
        return 0;
    }
}

int sc_sig_tab_add(unsigned set, int *id)
{
    struct sigaction sa;
    int installed[SC_SIG_VARIANTS];
    unsigned valid;
    int slot = -1;
    int i;

    if (id == NULL)
        return -SC_E_INVAL;
    valid = (1u << SC_SIG_VARIANTS) - 1u;
    if (set == 0 || (set & ~valid) != 0)
        return -SC_E_INVAL;
    for (i = 0; i < SC_SIG_VARIANTS; i++) {
        if ((set & (1u << i)) != 0 && sc_sig_num(i) == 0)
            return -SC_E_UNSUPPORTED;
    }

    sc_sig_lock_acquire();
    if ((set & (sc_sig_watched | sc_sig_raw)) != 0) {
        sc_sig_lock_release();
        return -SC_E_EXISTS;
    }
    for (i = 0; i < SC_SIG_MAX; i++) {
        if (!sc_sig_tab[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        sc_sig_lock_release();
        return -SC_E_NOMEM;
    }
    memset(&sc_sig_tab[slot], 0, sizeof sc_sig_tab[slot]);
    sc_sig_pipe_ensure();
    (void)__sync_fetch_and_and(&sc_sig_pending_bits, ~set);

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = sc_sig_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    for (i = 0; i < SC_SIG_VARIANTS; i++)
        installed[i] = 0;
    for (i = 0; i < SC_SIG_VARIANTS; i++) {
        int num;
        if ((set & (1u << i)) == 0)
            continue;
        num = sc_sig_num(i);
        if (sigaction(num, &sa, &sc_sig_tab[slot].prev[i]) != 0) {
            int e = errno;
            int j;
            for (j = 0; j < SC_SIG_VARIANTS; j++) {
                if (installed[j]) {
                    int num2 = sc_sig_num(j);
                    (void)sigaction(num2, &sc_sig_tab[slot].prev[j], NULL);
                }
            }
            memset(&sc_sig_tab[slot], 0, sizeof sc_sig_tab[slot]);
            sc_sig_lock_release();
            return sc_errmap(e);
        }
        installed[i] = 1;
        sc_sig_tab[slot].has_prev[i] = 1;
    }
    sc_sig_tab[slot].set = set;
    sc_sig_tab[slot].used = 1;
    sc_sig_watched |= set;
    *id = slot;
    sc_sig_lock_release();
    return SC_OK;
}

void sc_sig_tab_remove(int id)
{
    unsigned set;
    int i;

    if (id < 0 || id >= SC_SIG_MAX)
        return;
    sc_sig_lock_acquire();
    if (!sc_sig_tab[id].used) {
        sc_sig_lock_release();
        return;
    }
    set = sc_sig_tab[id].set;
    for (i = 0; i < SC_SIG_VARIANTS; i++) {
        if ((set & (1u << i)) != 0 && sc_sig_tab[id].has_prev[i]) {
            int num = sc_sig_num(i);
            if (num != 0)
                (void)sigaction(num, &sc_sig_tab[id].prev[i], NULL);
        }
    }
    sc_sig_watched &= ~set;
    (void)__sync_fetch_and_and(&sc_sig_pending_bits, ~set);
    memset(&sc_sig_tab[id], 0, sizeof sc_sig_tab[id]);
    sc_sig_lock_release();
}

int sc_sig_tab_is_used(int id)
{
    int used;

    if (id < 0 || id >= SC_SIG_MAX)
        return 0;
    sc_sig_lock_acquire();
    used = sc_sig_tab[id].used;
    sc_sig_lock_release();
    return used;
}

unsigned sc_sig_tab_pending(int id)
{
    unsigned set;
    unsigned bits;

    if (id < 0 || id >= SC_SIG_MAX)
        return 0;
    sc_sig_lock_acquire();
    if (!sc_sig_tab[id].used) {
        sc_sig_lock_release();
        return 0;
    }
    set = sc_sig_tab[id].set;
    sc_sig_lock_release();
    bits = (unsigned)__sync_val_compare_and_swap(&sc_sig_pending_bits, 0u, 0u);
    return bits & set;
}

int sc_sig_tab_take(int id)
{
    unsigned set;
    int i;

    if (id < 0 || id >= SC_SIG_MAX)
        return -1;
    sc_sig_lock_acquire();
    if (!sc_sig_tab[id].used) {
        sc_sig_lock_release();
        return -1;
    }
    set = sc_sig_tab[id].set;
    for (;;) {
        unsigned cur = (unsigned)__sync_val_compare_and_swap(
            &sc_sig_pending_bits, 0u, 0u);
        unsigned m = cur & set;
        unsigned bit;
        if (m == 0) {
            sc_sig_lock_release();
            return -1;
        }
        for (i = 0; i < SC_SIG_VARIANTS; i++) {
            if ((m & (1u << i)) != 0)
                break;
        }
        bit = 1u << i;
        if (__sync_bool_compare_and_swap(&sc_sig_pending_bits, cur, cur & ~bit)) {
            sc_sig_lock_release();
            return i;
        }
    }
}

int sc_sig_tab_wait_fd(void)
{
    return sc_sig_pipe_r;
}

void sc_sig_tab_drain(void)
{
    int fd = sc_sig_pipe_r;
    int saved = errno;
    char buf[64];

    if (fd < 0)
        return;
    for (;;) {
        ssize_t r = read(fd, buf, sizeof buf);
        if (r > 0)
            continue;
        if (r < 0 && errno == EINTR)
            continue;
        break;
    }
    errno = saved;
}

int sc_sig_tab_is_watched(int sig)
{
    int r;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return 0;
    sc_sig_lock_acquire();
    r = (sc_sig_watched & (1u << sig)) != 0;
    sc_sig_lock_release();
    return r;
}

int sc_sig_tab_is_raw(int sig)
{
    int r;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return 0;
    sc_sig_lock_acquire();
    r = (sc_sig_raw & (1u << sig)) != 0;
    sc_sig_lock_release();
    return r;
}

int sc_sig_tab_raw_acquire(int sig)
{
    unsigned bit;

    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    bit = 1u << sig;
    sc_sig_lock_acquire();
    if ((sc_sig_watched & bit) != 0 || (sc_sig_raw & bit) != 0) {
        sc_sig_lock_release();
        return -SC_E_EXISTS;
    }
    sc_sig_raw |= bit;
    sc_sig_lock_release();
    return SC_OK;
}

int sc_sig_tab_raw_release(int sig)
{
    if (sig < 0 || sig >= SC_SIG_VARIANTS)
        return -SC_E_INVAL;
    sc_sig_lock_acquire();
    sc_sig_raw &= ~(1u << sig);
    sc_sig_lock_release();
    return SC_OK;
}
