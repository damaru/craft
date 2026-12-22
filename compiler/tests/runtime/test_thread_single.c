#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "craft_thread.h"

static void add_fn(void *env) {
    sc_atomic32_t *sum = (sc_atomic32_t *)env;
    (void)sc_atomic32_fetch_add(sum, 21, SC_SEQ_CST);
}

int main(void) {
    sc_scope_t sc = SC_SCOPE_INIT;
    sc_task_t t1, t2;
    sc_mutex_t mu = SC_MUTEX_INIT;
    sc_rwlock_t rw = SC_RWLOCK_INIT;
    sc_atomic32_t sum = SC_ATOMIC32_INIT(0);
    sc_chan_t *ch = NULL;
    int v = 99, out = 0;

    sc_thread_init();
    assert(sc_mutex_lock(&mu) == SC_OK);
    assert(sc_mutex_trylock(&mu) == SC_BUSY);
    sc_mutex_unlock(&mu);

    assert(sc_rwlock_read(&rw) == SC_OK);
    assert(sc_rwlock_try_write(&rw) == SC_BUSY);
    sc_rwlock_read_unlock(&rw);

    sc_scope_enter(&sc, 0);
    assert(sc_task_start(&sc, &t1, add_fn, &sum) == SC_OK);
    assert(sc_task_start(&sc, &t2, add_fn, &sum) == SC_OK);
    sc_scope_exit(&sc);
    assert(sc_atomic32_load(&sum, SC_SEQ_CST) == 42);

    assert(sc_chan_new(&ch, sizeof(int), sizeof(int), 2) == SC_OK);
    assert(sc_chan_send(ch, &v) == SC_OK);
    {
        sc_select_arm arm = { SC_ARM_RECV, ch, &out, 0 };
        assert(sc_select(&arm, 1, 0, 0, 1) == 0 && arm.status == SC_OK && out == 99);
        assert(sc_select(&arm, 1, 0, 0, 1) == SC_SELECT_DEFAULT);
    }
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

    puts("PASS test_thread_single");
    return 0;
}
