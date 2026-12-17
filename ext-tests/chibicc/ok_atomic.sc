// source: refs/chibicc/test/atomic.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: test is dominated by C11 _Atomic operations and pthread threads;
// skip: SafeC has no C-equivalent for atomic_compare_exchange_weak,
// skip: atomic_exchange, or pthread_create/join in this subset.