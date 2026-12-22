#include "craft_thread.h"

/* Width-parameterized C11 atomic operations instantiated with -DSC_W=8|16|32|64
 * by the lowering stage's sc_rt_archive rule. */

static int map_ord(int ord) {
    switch (ord) {
    case SC_RELAXED: return __ATOMIC_RELAXED;
    case SC_ACQUIRE: return __ATOMIC_ACQUIRE;
    case SC_RELEASE: return __ATOMIC_RELEASE;
    case SC_ACQ_REL: return __ATOMIC_ACQ_REL;
    default:         return __ATOMIC_SEQ_CST;
    }
}

#if SC_W == 8
#define T_VAL uint8_t
#define T_AT  sc_atomic8_t
#define FN(x) sc_atomic8_##x
#elif SC_W == 16
#define T_VAL uint16_t
#define T_AT  sc_atomic16_t
#define FN(x) sc_atomic16_##x
#elif SC_W == 32
#define T_VAL uint32_t
#define T_AT  sc_atomic32_t
#define FN(x) sc_atomic32_##x
#elif SC_W == 64
#define T_VAL uint64_t
#define T_AT  sc_atomic64_t
#define FN(x) sc_atomic64_##x
void sc_atomic_fence(int ord) { __atomic_thread_fence(map_ord(ord)); }
#else
#error "SC_W must be 8, 16, 32, or 64"
#endif

T_VAL FN(load)(const T_AT *a, int ord) {
    return __atomic_load_n(&a->v, map_ord(ord));
}

void FN(store)(T_AT *a, T_VAL v, int ord) {
    __atomic_store_n(&a->v, v, map_ord(ord));
}

T_VAL FN(swap)(T_AT *a, T_VAL v, int ord) {
    return __atomic_exchange_n(&a->v, v, map_ord(ord));
}

int FN(cas)(T_AT *a, T_VAL *expected, T_VAL desired, int ok, int fail) {
    return __atomic_compare_exchange_n(&a->v, expected, desired, 0, map_ord(ok), map_ord(fail)) ? 1 : 0;
}

T_VAL FN(fetch_add)(T_AT *a, T_VAL v, int ord) {
    return __atomic_fetch_add(&a->v, v, map_ord(ord));
}

T_VAL FN(fetch_sub)(T_AT *a, T_VAL v, int ord) {
    return __atomic_fetch_sub(&a->v, v, map_ord(ord));
}

T_VAL FN(fetch_and)(T_AT *a, T_VAL v, int ord) {
    return __atomic_fetch_and(&a->v, v, map_ord(ord));
}

T_VAL FN(fetch_or)(T_AT *a, T_VAL v, int ord) {
    return __atomic_fetch_or(&a->v, v, map_ord(ord));
}

T_VAL FN(fetch_xor)(T_AT *a, T_VAL v, int ord) {
    return __atomic_fetch_xor(&a->v, v, map_ord(ord));
}

int FN(is_lock_free)(void) {
    return __atomic_always_lock_free(sizeof(T_VAL), 0) ? 1 : 0;
}
