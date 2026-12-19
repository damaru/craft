#include "safec_thread.h"
#include "safec_trap.h"
#include "single.h"

#include <string.h>

typedef struct sc_s_mutex {
    int locked;
} sc_s_mutex;

typedef struct sc_s_rwlock {
    int readers;
    int writer;
} sc_s_rwlock;

typedef struct sc_s_cond {
    sc_mutex_t *bound_mu;
} sc_s_cond;

typedef char sc_s_chk_mu[(sizeof(sc_s_mutex) <= SC_MUTEX_SIZE) ? 1 : -1];
typedef char sc_s_chk_rw[(sizeof(sc_s_rwlock) <= SC_RWLOCK_SIZE) ? 1 : -1];
typedef char sc_s_chk_cv[(sizeof(sc_s_cond) <= SC_COND_SIZE) ? 1 : -1];

int sc_mutex_lock_nc(sc_mutex_t *m) {
    sc_s_mutex *pm = (sc_s_mutex *)m;
    if (pm->locked)
        sc_trap_deadlock("mutex");
    pm->locked = 1;
    return SC_OK;
}

int sc_mutex_lock(sc_mutex_t *m) {
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    return sc_mutex_lock_nc(m);
}

int sc_mutex_trylock(sc_mutex_t *m) {
    sc_s_mutex *pm = (sc_s_mutex *)m;
    if (pm->locked)
        return SC_BUSY;
    pm->locked = 1;
    return SC_OK;
}

void sc_mutex_unlock(sc_mutex_t *m) {
    ((sc_s_mutex *)m)->locked = 0;
}

void sc_mutex_destroy(sc_mutex_t *m) {
    ((sc_s_mutex *)m)->locked = 0;
}

int sc_rwlock_read_nc(sc_rwlock_t *l) {
    sc_s_rwlock *rw = (sc_s_rwlock *)l;
    if (rw->writer)
        sc_trap_deadlock("rwlock");
    rw->readers++;
    return SC_OK;
}

int sc_rwlock_read(sc_rwlock_t *l) {
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    return sc_rwlock_read_nc(l);
}

int sc_rwlock_try_read(sc_rwlock_t *l) {
    sc_s_rwlock *rw = (sc_s_rwlock *)l;
    if (rw->writer)
        return SC_BUSY;
    rw->readers++;
    return SC_OK;
}

int sc_rwlock_write_nc(sc_rwlock_t *l) {
    sc_s_rwlock *rw = (sc_s_rwlock *)l;
    if (rw->writer || rw->readers > 0)
        sc_trap_deadlock("rwlock");
    rw->writer = 1;
    return SC_OK;
}

int sc_rwlock_write(sc_rwlock_t *l) {
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    return sc_rwlock_write_nc(l);
}

int sc_rwlock_try_write(sc_rwlock_t *l) {
    sc_s_rwlock *rw = (sc_s_rwlock *)l;
    if (rw->writer || rw->readers > 0)
        return SC_BUSY;
    rw->writer = 1;
    return SC_OK;
}

void sc_rwlock_read_unlock(sc_rwlock_t *l) {
    sc_s_rwlock *rw = (sc_s_rwlock *)l;
    if (rw->readers > 0)
        rw->readers--;
}

void sc_rwlock_write_unlock(sc_rwlock_t *l) {
    ((sc_s_rwlock *)l)->writer = 0;
}

void sc_rwlock_destroy(sc_rwlock_t *l) {
    memset(l, 0, sizeof(sc_s_rwlock));
}

int sc_cond_wait(sc_cond_t *c, sc_mutex_t *m) {
    sc_s_cond *pc = (sc_s_cond *)c;
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    if (!pc->bound_mu)
        pc->bound_mu = m;
    else if (pc->bound_mu != m) {
        const char *msg = "condvar used with different mutex";
        sc_trap_explicit("thread", 0, 0, (const uint8_t *)msg, strlen(msg));
    }
    sc_trap_deadlock("condvar");
}

int sc_cond_wait_timeout(sc_cond_t *c, sc_mutex_t *m, uint64_t ms) {
    sc_s_cond *pc = (sc_s_cond *)c;
    (void)ms;
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    if (!pc->bound_mu)
        pc->bound_mu = m;
    return SC_TIMEOUT;
}

void sc_cond_notify_one(sc_cond_t *c) { (void)c; }
void sc_cond_notify_all(sc_cond_t *c) { (void)c; }
void sc_cond_destroy(sc_cond_t *c) { ((sc_s_cond *)c)->bound_mu = NULL; }
