#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "safec_gc.h"

static void *worker(void *arg) {
    int *out = (int *)arg;
    char *s;

    sc_gc_thread_register();
    s = (char *)sc_gc_alloc(64);
    strcpy(s, "from-thread");
    assert(strcmp(s, "from-thread") == 0);
    *out = 1;
    sc_gc_thread_unregister();
    return NULL;
}

int main(void) {
    char *p;
    void *tr;
    pthread_t th;
    int done = 0;

    sc_gc_init();
    p = (char *)sc_gc_alloc(128);
    assert(p != NULL);
    strcpy(p, "boehm-ok");
    assert(strcmp(p, "boehm-ok") == 0);

    assert(sc_gc_try_alloc(32) != NULL);

    tr = sc_gc_alloc_traced(64);
    assert(tr != NULL);
    sc_gc_free_traced(tr);

    tr = sc_gc_try_alloc_traced(64);
    assert(tr != NULL);
    sc_gc_free_traced(tr);

    assert(pthread_create(&th, NULL, worker, &done) == 0);
    assert(pthread_join(th, NULL) == 0);
    assert(done == 1);

    puts("PASS test_gc_boehm");
    return 0;
}
