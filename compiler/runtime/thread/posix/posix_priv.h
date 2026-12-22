#ifndef SC_THREAD_POSIX_PRIV_H
#define SC_THREAD_POSIX_PRIV_H

#include <pthread.h>
#include <stdint.h>
#include <time.h>

#include "craft_thread.h"
#include "craft_trap.h"

typedef struct sc_p_scope sc_p_scope;
typedef struct sc_p_tcb sc_p_tcb;

struct sc_p_tcb {
    pthread_mutex_t mu;
    pthread_cond_t cv;
    int cancelled;
    int hook_running;
    int has_deadline;
    uint64_t deadline_ms;
    void (*cancel_hook)(void *);
    void *cancel_arg;
    void *slot;
    void (*slot_dtor)(void *);
    /* Scope body tasks are pushed on the thread's task stack; the enclosing
       scope and its deadline are inherited by nested scopes and children. */
    sc_p_scope *scope;
    sc_p_scope *deadline_scope;
    sc_p_tcb *parent_body;
    sc_p_scope *child_scopes;
    int is_body;
};

typedef struct sc_p_task {
    pthread_t th;
    int started;
    int joined;
    sc_task_fn fn;
    void *env;
    sc_p_tcb *tcb;
    struct sc_p_task *next;
} sc_p_task;

struct sc_p_scope {
    pthread_mutex_t mu;
    int inited;
    int cancelled;
    int has_deadline;
    uint64_t deadline_ms;
    sc_p_task *head;
    sc_p_tcb *body;
    sc_p_tcb *owner;
    sc_p_scope *next_child;
};

typedef struct sc_p_mutex {
    pthread_mutex_t mu;
    int inited;
} sc_p_mutex;

typedef struct sc_p_rwlock {
    pthread_mutex_t mu;
    pthread_cond_t rcv;
    pthread_cond_t wcv;
    int inited;
    int readers;
    int writer;
    int waiting_writers;
} sc_p_rwlock;

typedef struct sc_p_cond {
    pthread_cond_t cv;
    int inited;
    sc_mutex_t *bound_mu;
} sc_p_cond;

typedef char sc_chk_scope[(sizeof(sc_p_scope) <= SC_SCOPE_SIZE) ? 1 : -1];
typedef char sc_chk_task[(sizeof(sc_p_task) <= SC_TASK_SIZE) ? 1 : -1];
typedef char sc_chk_mutex[(sizeof(sc_p_mutex) <= SC_MUTEX_SIZE) ? 1 : -1];
typedef char sc_chk_rwlock[(sizeof(sc_p_rwlock) <= SC_RWLOCK_SIZE) ? 1 : -1];
typedef char sc_chk_cond[(sizeof(sc_p_cond) <= SC_COND_SIZE) ? 1 : -1];

extern pthread_mutex_t sc_p_init_mu;

uint64_t sc_p_now_ms(void);
void sc_p_abs_timespec(struct timespec *ts, uint64_t abs_ms);
sc_p_tcb *sc_p_self(void);
void sc_p_tcb_init(sc_p_tcb *t);
void sc_p_tcb_destroy(sc_p_tcb *t);
void sc_p_tcb_cancel(sc_p_tcb *t);
void sc_p_mutex_ensure(sc_p_mutex *pm);
void sc_p_rwlock_ensure(sc_p_rwlock *rw);
void sc_p_cond_ensure(sc_p_cond *pc, sc_mutex_t *m);

#endif
