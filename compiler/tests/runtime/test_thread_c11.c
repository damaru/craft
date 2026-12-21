#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "safec_thread.h"

static sc_atomic32_t g_sum = SC_ATOMIC32_INIT(0);

static void worker_add(void *env) {
    int v = *(int *)env;
    (void)sc_atomic32_fetch_add(&g_sum, (uint32_t)v, SC_SEQ_CST);
}

int main(void) {
    sc_scope_t sc = SC_SCOPE_INIT;
    sc_task_t t1, t2;
    int a = 15, b = 27;
    sc_mutex_t mu = SC_MUTEX_INIT;
    sc_rwlock_t rw = SC_RWLOCK_INIT;
    sc_chan_t *ch = NULL;
    int32_t sent = 99, got = 0;
    sc_select_arm arm;

    assert(sc_thread_abi_1 == 1);
    sc_scope_enter(&sc, 0);
    assert(sc_task_start(&sc, &t1, worker_add, &a) == SC_OK);
    assert(sc_task_start(&sc, &t2, worker_add, &b) == SC_OK);
    assert(sc_task_join(&t1) == SC_OK);
    assert(sc_task_join(&t2) == SC_OK);
    sc_scope_exit(&sc);
    assert(sc_atomic32_load(&g_sum, SC_SEQ_CST) == 42u);

    assert(sc_mutex_lock(&mu) == SC_OK);
    assert(sc_mutex_trylock(&mu) == SC_BUSY);
    sc_mutex_unlock(&mu);
    sc_mutex_destroy(&mu);

    assert(sc_rwlock_read(&rw) == SC_OK);
    assert(sc_rwlock_try_write(&rw) == SC_BUSY);
    sc_rwlock_read_unlock(&rw);
    assert(sc_rwlock_write(&rw) == SC_OK);
    sc_rwlock_write_unlock(&rw);
    sc_rwlock_destroy(&rw);

    assert(sc_chan_new(&ch, sizeof(int32_t), 4, 2) == SC_OK);
    assert(sc_chan_send(ch, &sent) == SC_OK);
    arm.kind = SC_ARM_RECV;
    arm.chan = ch;
    arm.buf = &got;
    arm.status = 0;
    assert(sc_select(&arm, 1, 0, 0, 1) == 0);
    assert(arm.status == SC_OK && got == 99);
    sc_chan_close(ch);
    sc_chan_free(ch);

    /* Scope body deadline and nested scope isolation (spec/concurrency.md §2). */
    {
        sc_scope_t outer = SC_SCOPE_INIT;
        sc_scope_t inner = SC_SCOPE_INIT;

        sc_scope_enter(&outer, 0);
        sc_scope_enter(&inner, 20);
        assert(sc_sleep_ms(5000) == SC_CANCELLED);
        assert(sc_task_cancelled() == 1);
        sc_scope_exit(&inner);
        assert(sc_task_cancelled() == 0);
        sc_scope_exit(&outer);
    }
    return 0;
}
