#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "craft_thread.h"

typedef struct WorkArg {
    sc_atomic32_t *sum;
    sc_chan_t *ch;
    int val;
} WorkArg;

static void add_worker(void *env) {
    WorkArg *w = (WorkArg *)env;
    int v = w->val;
    (void)sc_atomic32_fetch_add(w->sum, (uint32_t)v, SC_SEQ_CST);
    assert(sc_chan_send(w->ch, &v) == SC_OK);
}

int main(void) {
    sc_scope_t sc = SC_SCOPE_INIT;
    sc_task_t t1, t2;
    sc_mutex_t mu = SC_MUTEX_INIT;
    sc_rwlock_t rw = SC_RWLOCK_INIT;
    sc_atomic32_t sum = SC_ATOMIC32_INIT(0);
    sc_chan_t *ch = NULL;
    WorkArg a1, a2;
    int r1 = 0, r2 = 0;

    sc_thread_init();
    assert(sc_thread_abi_1 == 1);
    assert(sc_atomic64_is_lock_free() == 1);

    /* Mutex & RWLock */
    assert(sc_mutex_lock(&mu) == SC_OK);
    assert(sc_mutex_trylock(&mu) == SC_BUSY);
    sc_mutex_unlock(&mu);
    sc_mutex_destroy(&mu);

    assert(sc_rwlock_read(&rw) == SC_OK);
    assert(sc_rwlock_try_write(&rw) == SC_BUSY);
    sc_rwlock_read_unlock(&rw);
    assert(sc_rwlock_write(&rw) == SC_OK);
    assert(sc_rwlock_try_read(&rw) == SC_BUSY);
    sc_rwlock_write_unlock(&rw);
    sc_rwlock_destroy(&rw);

    /* Scope + parallel tasks + channel + select */
    assert(sc_chan_new(&ch, sizeof(int), sizeof(int), 4) == SC_OK);
    a1.sum = &sum; a1.ch = ch; a1.val = 17;
    a2.sum = &sum; a2.ch = ch; a2.val = 25;

    sc_scope_enter(&sc, 0);
    assert(sc_task_start(&sc, &t1, add_worker, &a1) == SC_OK);
    assert(sc_task_start(&sc, &t2, add_worker, &a2) == SC_OK);
    assert(sc_task_join(&t1) == SC_OK);
    assert(sc_task_join(&t2) == SC_OK);
    sc_scope_exit(&sc);

    assert(sc_atomic32_load(&sum, SC_SEQ_CST) == 42);
    {
        sc_select_arm arm = { SC_ARM_RECV, ch, &r1, 0 };
        assert(sc_select(&arm, 1, 100, 1, 0) == 0 && arm.status == SC_OK);
    }
    assert(sc_chan_recv(ch, &r2) == SC_OK);
    assert(r1 + r2 == 42);
    sc_chan_close(ch);
    sc_chan_free(ch);

    /* A scope timeout bounds the scope body task itself (spec/concurrency.md
       §2, §4; spec/bindings.md §2.4). */
    {
        sc_scope_t body_sc = SC_SCOPE_INIT;

        sc_scope_enter(&body_sc, 50);
        assert(sc_sleep_ms(5000) == SC_CANCELLED);
        assert(sc_task_cancelled() == 1);
        assert(sc_task_budget_ms() == 0);
        sc_scope_exit(&body_sc);
        assert(sc_task_cancelled() == 0);
        assert(sc_task_budget_ms() == -1);
    }

    /* A nested scope's deadline cancels its own body and tasks, not the
       enclosing scope body. */
    {
        sc_scope_t outer = SC_SCOPE_INIT;
        sc_scope_t inner = SC_SCOPE_INIT;

        sc_scope_enter(&outer, 0);
        sc_scope_enter(&inner, 20);
        assert(sc_sleep_ms(5000) == SC_CANCELLED);
        sc_scope_exit(&inner);
        assert(sc_task_cancelled() == 0);
        sc_scope_exit(&outer);
    }

    puts("PASS test_thread_posix");
    return 0;
}
