#include "c11_priv.h"

static void ensure_mutex(sc_c11_mutex_t *m) {
    if (!m->inited) {
        (void)mtx_init(&m->mu, mtx_plain);
        m->inited = 1;
    }
}

int sc_mutex_lock(sc_mutex_t *m) {
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    if (sc_task_cancelled())
        return SC_CANCELLED;
    ensure_mutex(cm);
    mtx_lock(&cm->mu);
    return SC_OK;
}

int sc_mutex_lock_nc(sc_mutex_t *m) {
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    ensure_mutex(cm);
    mtx_lock(&cm->mu);
    return SC_OK;
}

int sc_mutex_trylock(sc_mutex_t *m) {
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    ensure_mutex(cm);
    return mtx_trylock(&cm->mu) == thrd_success ? SC_OK : SC_BUSY;
}

void sc_mutex_unlock(sc_mutex_t *m) {
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    if (cm->inited)
        mtx_unlock(&cm->mu);
}

void sc_mutex_destroy(sc_mutex_t *m) {
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    if (cm->inited) {
        mtx_destroy(&cm->mu);
        cm->inited = 0;
    }
}

static void ensure_rwlock(sc_c11_rwlock_t *l) {
    if (!l->inited) {
        (void)mtx_init(&l->mu, mtx_plain);
        (void)cnd_init(&l->rd_cv);
        (void)cnd_init(&l->wr_cv);
        l->inited = 1;
    }
}

int sc_rwlock_read(sc_rwlock_t *l) {
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return sc_rwlock_read_nc(l);
}

int sc_rwlock_read_nc(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    ensure_rwlock(rw);
    mtx_lock(&rw->mu);
    while (rw->writer || rw->waiting_writers > 0)
        cnd_wait(&rw->rd_cv, &rw->mu);
    rw->readers++;
    mtx_unlock(&rw->mu);
    return SC_OK;
}

int sc_rwlock_write(sc_rwlock_t *l) {
    if (sc_task_cancelled())
        return SC_CANCELLED;
    return sc_rwlock_write_nc(l);
}

int sc_rwlock_write_nc(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    ensure_rwlock(rw);
    mtx_lock(&rw->mu);
    rw->waiting_writers++;
    while (rw->writer || rw->readers > 0)
        cnd_wait(&rw->wr_cv, &rw->mu);
    rw->waiting_writers--;
    rw->writer = 1;
    mtx_unlock(&rw->mu);
    return SC_OK;
}

int sc_rwlock_try_read(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    int rc = SC_BUSY;
    ensure_rwlock(rw);
    mtx_lock(&rw->mu);
    if (!rw->writer && rw->waiting_writers == 0) {
        rw->readers++;
        rc = SC_OK;
    }
    mtx_unlock(&rw->mu);
    return rc;
}

int sc_rwlock_try_write(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    int rc = SC_BUSY;
    ensure_rwlock(rw);
    mtx_lock(&rw->mu);
    if (!rw->writer && rw->readers == 0) {
        rw->writer = 1;
        rc = SC_OK;
    }
    mtx_unlock(&rw->mu);
    return rc;
}

void sc_rwlock_read_unlock(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    if (!rw->inited)
        return;
    mtx_lock(&rw->mu);
    if (rw->readers > 0)
        rw->readers--;
    if (rw->readers == 0 && rw->waiting_writers > 0)
        cnd_signal(&rw->wr_cv);
    mtx_unlock(&rw->mu);
}

void sc_rwlock_write_unlock(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    if (!rw->inited)
        return;
    mtx_lock(&rw->mu);
    rw->writer = 0;
    if (rw->waiting_writers > 0)
        cnd_signal(&rw->wr_cv);
    else
        cnd_broadcast(&rw->rd_cv);
    mtx_unlock(&rw->mu);
}

void sc_rwlock_destroy(sc_rwlock_t *l) {
    sc_c11_rwlock_t *rw = (sc_c11_rwlock_t *)l;
    if (rw->inited) {
        cnd_destroy(&rw->rd_cv);
        cnd_destroy(&rw->wr_cv);
        mtx_destroy(&rw->mu);
        rw->inited = 0;
    }
}

static void ensure_cond(sc_c11_cond_t *c) {
    if (!c->inited) {
        (void)cnd_init(&c->cv);
        c->inited = 1;
    }
}

int sc_cond_wait(sc_cond_t *c, sc_mutex_t *m) {
    sc_c11_cond_t *cc = (sc_c11_cond_t *)c;
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    ensure_cond(cc);
    ensure_mutex(cm);
    (void)cnd_wait(&cc->cv, &cm->mu);
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_cond_wait_timeout(sc_cond_t *c, sc_mutex_t *m, uint64_t ms) {
    sc_c11_cond_t *cc = (sc_c11_cond_t *)c;
    sc_c11_mutex_t *cm = (sc_c11_mutex_t *)m;
    struct timespec ts;
    int rc;
    ensure_cond(cc);
    ensure_mutex(cm);
    (void)timespec_get(&ts, TIME_UTC);
    ts.tv_sec += (time_t)(ms / 1000u);
    ts.tv_nsec += (long)((ms % 1000u) * UINT64_C(1000000));
    if (ts.tv_nsec >= 1000000000L) {
        ts.tv_sec += 1;
        ts.tv_nsec -= 1000000000L;
    }
    rc = cnd_timedwait(&cc->cv, &cm->mu, &ts);
    if (rc == thrd_timedout)
        return SC_TIMEOUT;
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

void sc_cond_notify_one(sc_cond_t *c) {
    sc_c11_cond_t *cc = (sc_c11_cond_t *)c;
    if (cc->inited)
        cnd_signal(&cc->cv);
}

void sc_cond_notify_all(sc_cond_t *c) {
    sc_c11_cond_t *cc = (sc_c11_cond_t *)c;
    if (cc->inited)
        cnd_broadcast(&cc->cv);
}

void sc_cond_destroy(sc_cond_t *c) {
    sc_c11_cond_t *cc = (sc_c11_cond_t *)c;
    if (cc->inited) {
        cnd_destroy(&cc->cv);
        cc->inited = 0;
    }
}
