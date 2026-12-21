#ifndef SC_C11_PRIV_H
#define SC_C11_PRIV_H

#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <time.h>

#include "safec_thread.h"

typedef struct sc_c11_task sc_c11_task_t;
typedef struct sc_c11_scope sc_c11_scope_t;

struct sc_c11_scope {
    mtx_t mu;
    cnd_t cv;
    int inited;
    int active;
    int cancelled;
    uint64_t deadline_ns;
    sc_c11_task_t *head;
    sc_c11_task_t *body;
    sc_c11_task_t *owner;
    sc_c11_scope_t *next_child;
};

struct sc_c11_task {
    thrd_t thr;
    int started;
    int joined;
    atomic_int cancelled;
    uint64_t deadline_ns;
    sc_c11_scope_t *scope;
    sc_c11_scope_t *deadline_scope;
    sc_c11_task_t *parent;
    sc_c11_scope_t *child_scopes;
    sc_task_fn fn;
    void *env;
    sc_c11_task_t *next;
    void (*cancel_hook)(void *);
    void *cancel_arg;
    void *slot;
    void (*slot_dtor)(void *);
    int is_body;
};

typedef struct sc_c11_mutex {
    mtx_t mu;
    int inited;
} sc_c11_mutex_t;

typedef struct sc_c11_rwlock {
    mtx_t mu;
    cnd_t rd_cv;
    cnd_t wr_cv;
    int inited;
    int readers;
    int writer;
    int waiting_writers;
} sc_c11_rwlock_t;

typedef struct sc_c11_cond {
    cnd_t cv;
    int inited;
} sc_c11_cond_t;

typedef char sc_c11_chk_scope[(sizeof(sc_c11_scope_t) <= SC_SCOPE_SIZE) ? 1 : -1];
typedef char sc_c11_chk_task[(sizeof(sc_c11_task_t) <= SC_TASK_SIZE) ? 1 : -1];
typedef char sc_c11_chk_mutex[(sizeof(sc_c11_mutex_t) <= SC_MUTEX_SIZE) ? 1 : -1];
typedef char sc_c11_chk_rwlock[(sizeof(sc_c11_rwlock_t) <= SC_RWLOCK_SIZE) ? 1 : -1];
typedef char sc_c11_chk_cond[(sizeof(sc_c11_cond_t) <= SC_COND_SIZE) ? 1 : -1];

uint64_t sc_c11_now_ns(void);
sc_c11_task_t *sc_c11_cur_task(void);

#endif
