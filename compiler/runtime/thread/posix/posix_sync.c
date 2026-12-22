#include "posix_priv.h"

#include <errno.h>
#include <string.h>

void sc_p_mutex_ensure(sc_p_mutex *pm) {
    if (!__atomic_load_n(&pm->inited, __ATOMIC_ACQUIRE)) {
        pthread_mutex_lock(&sc_p_init_mu);
        if (!pm->inited) {
            pthread_mutex_init(&pm->mu, NULL);
            __atomic_store_n(&pm->inited, 1, __ATOMIC_RELEASE);
        }
        pthread_mutex_unlock(&sc_p_init_mu);
    }
}

int sc_mutex_lock_nc(sc_mutex_t *m) {
    sc_p_mutex *pm = (sc_p_mutex *)m;
    sc_p_mutex_ensure(pm);
    pthread_mutex_lock(&pm->mu);
    return SC_OK;
}

int sc_mutex_lock(sc_mutex_t *m) {
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return sc_mutex_lock_nc(m);
}

int sc_mutex_trylock(sc_mutex_t *m) {
    sc_p_mutex *pm = (sc_p_mutex *)m;
    sc_p_mutex_ensure(pm);
    return pthread_mutex_trylock(&pm->mu) == 0 ? SC_OK : SC_BUSY;
}

void sc_mutex_unlock(sc_mutex_t *m) {
    sc_p_mutex *pm = (sc_p_mutex *)m;
    pthread_mutex_unlock(&pm->mu);
}

void sc_mutex_destroy(sc_mutex_t *m) {
    sc_p_mutex *pm = (sc_p_mutex *)m;
    if (__atomic_load_n(&pm->inited, __ATOMIC_ACQUIRE)) {
        pthread_mutex_destroy(&pm->mu);
        pm->inited = 0;
    }
}

/* Writer-preference non-reentrant rwlock (Q182). */
void sc_p_rwlock_ensure(sc_p_rwlock *rw) {
    if (!__atomic_load_n(&rw->inited, __ATOMIC_ACQUIRE)) {
        pthread_mutex_lock(&sc_p_init_mu);
        if (!rw->inited) {
            pthread_mutex_init(&rw->mu, NULL);
            pthread_cond_init(&rw->rcv, NULL);
            pthread_cond_init(&rw->wcv, NULL);
            rw->readers = 0;
            rw->writer = 0;
            rw->waiting_writers = 0;
            __atomic_store_n(&rw->inited, 1, __ATOMIC_RELEASE);
        }
        pthread_mutex_unlock(&sc_p_init_mu);
    }
}

int sc_rwlock_read_nc(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    sc_p_rwlock_ensure(rw);
    pthread_mutex_lock(&rw->mu);
    while (rw->writer || rw->waiting_writers > 0)
        pthread_cond_wait(&rw->rcv, &rw->mu);
    rw->readers++;
    pthread_mutex_unlock(&rw->mu);
    return SC_OK;
}

int sc_rwlock_read(sc_rwlock_t *l) {
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return sc_rwlock_read_nc(l);
}

int sc_rwlock_try_read(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    int rc = SC_BUSY;
    sc_p_rwlock_ensure(rw);
    pthread_mutex_lock(&rw->mu);
    if (!rw->writer && rw->waiting_writers == 0) {
        rw->readers++;
        rc = SC_OK;
    }
    pthread_mutex_unlock(&rw->mu);
    return rc;
}

int sc_rwlock_write_nc(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    sc_p_rwlock_ensure(rw);
    pthread_mutex_lock(&rw->mu);
    rw->waiting_writers++;
    while (rw->writer || rw->readers > 0)
        pthread_cond_wait(&rw->wcv, &rw->mu);
    rw->waiting_writers--;
    rw->writer = 1;
    pthread_mutex_unlock(&rw->mu);
    return SC_OK;
}

int sc_rwlock_write(sc_rwlock_t *l) {
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return sc_rwlock_write_nc(l);
}

int sc_rwlock_try_write(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    int rc = SC_BUSY;
    sc_p_rwlock_ensure(rw);
    pthread_mutex_lock(&rw->mu);
    if (!rw->writer && rw->readers == 0) {
        rw->writer = 1;
        rc = SC_OK;
    }
    pthread_mutex_unlock(&rw->mu);
    return rc;
}

void sc_rwlock_read_unlock(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    pthread_mutex_lock(&rw->mu);
    rw->readers--;
    if (rw->readers == 0 && rw->waiting_writers > 0)
        pthread_cond_signal(&rw->wcv);
    pthread_mutex_unlock(&rw->mu);
}

void sc_rwlock_write_unlock(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    pthread_mutex_lock(&rw->mu);
    rw->writer = 0;
    if (rw->waiting_writers > 0)
        pthread_cond_signal(&rw->wcv);
    else
        pthread_cond_broadcast(&rw->rcv);
    pthread_mutex_unlock(&rw->mu);
}

void sc_rwlock_destroy(sc_rwlock_t *l) {
    sc_p_rwlock *rw = (sc_p_rwlock *)l;
    if (__atomic_load_n(&rw->inited, __ATOMIC_ACQUIRE)) {
        pthread_cond_destroy(&rw->rcv);
        pthread_cond_destroy(&rw->wcv);
        pthread_mutex_destroy(&rw->mu);
        rw->inited = 0;
    }
}

/* Condvar bound to its first mutex (link Req 21). */
void sc_p_cond_ensure(sc_p_cond *pc, sc_mutex_t *m) {
    if (!__atomic_load_n(&pc->inited, __ATOMIC_ACQUIRE)) {
        pthread_mutex_lock(&sc_p_init_mu);
        if (!pc->inited) {
            pthread_condattr_t ca;
            pthread_condattr_init(&ca);
            pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
            pthread_cond_init(&pc->cv, &ca);
            pthread_condattr_destroy(&ca);
            pc->bound_mu = m;
            __atomic_store_n(&pc->inited, 1, __ATOMIC_RELEASE);
        }
        pthread_mutex_unlock(&sc_p_init_mu);
    }
    if (m && pc->bound_mu && pc->bound_mu != m) {
        const char *msg = "condvar used with different mutex";
        sc_trap_explicit("thread", 0, 0, (const uint8_t *)msg, strlen(msg));
    }
}

int sc_cond_wait(sc_cond_t *c, sc_mutex_t *m) {
    sc_p_cond *pc = (sc_p_cond *)c;
    sc_p_mutex *pm = (sc_p_mutex *)m;
    if (sc_task_cancelled())
        return SC_CANCELLED;
    sc_p_cond_ensure(pc, m);
    pthread_cond_wait(&pc->cv, &pm->mu);
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_cond_wait_timeout(sc_cond_t *c, sc_mutex_t *m, uint64_t ms) {
    sc_p_cond *pc = (sc_p_cond *)c;
    sc_p_mutex *pm = (sc_p_mutex *)m;
    struct timespec ts;
    int r;

    if (sc_task_cancelled())
        return SC_CANCELLED;
    sc_p_cond_ensure(pc, m);
    sc_p_abs_timespec(&ts, sc_p_now_ms() + ms);
    r = pthread_cond_timedwait(&pc->cv, &pm->mu, &ts);
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return r == ETIMEDOUT ? SC_TIMEOUT : SC_OK;
}

void sc_cond_notify_one(sc_cond_t *c) {
    sc_p_cond *pc = (sc_p_cond *)c;
    if (__atomic_load_n(&pc->inited, __ATOMIC_ACQUIRE))
        pthread_cond_signal(&pc->cv);
}

void sc_cond_notify_all(sc_cond_t *c) {
    sc_p_cond *pc = (sc_p_cond *)c;
    if (__atomic_load_n(&pc->inited, __ATOMIC_ACQUIRE))
        pthread_cond_broadcast(&pc->cv);
}

void sc_cond_destroy(sc_cond_t *c) {
    sc_p_cond *pc = (sc_p_cond *)c;
    if (__atomic_load_n(&pc->inited, __ATOMIC_ACQUIRE)) {
        pthread_cond_destroy(&pc->cv);
        pc->inited = 0;
        pc->bound_mu = NULL;
    }
}
