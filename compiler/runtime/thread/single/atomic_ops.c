#include "safec_thread.h"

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
void sc_atomic_fence(int ord) { (void)ord; }
#else
#error "SC_W must be 8, 16, 32, or 64"
#endif

T_VAL FN(load)(const T_AT *a, int ord) { (void)ord; return a->v; }
void FN(store)(T_AT *a, T_VAL v, int ord) { (void)ord; a->v = v; }
T_VAL FN(swap)(T_AT *a, T_VAL v, int ord) { T_VAL old = a->v; (void)ord; a->v = v; return old; }
int FN(cas)(T_AT *a, T_VAL *expected, T_VAL desired, int ok, int fail) {
    (void)ok; (void)fail;
    if (a->v == *expected) { a->v = desired; return 1; }
    *expected = a->v;
    return 0;
}
T_VAL FN(fetch_add)(T_AT *a, T_VAL v, int ord) { T_VAL old = a->v; (void)ord; a->v = (T_VAL)(old + v); return old; }
T_VAL FN(fetch_sub)(T_AT *a, T_VAL v, int ord) { T_VAL old = a->v; (void)ord; a->v = (T_VAL)(old - v); return old; }
T_VAL FN(fetch_and)(T_AT *a, T_VAL v, int ord) { T_VAL old = a->v; (void)ord; a->v = (T_VAL)(old & v); return old; }
T_VAL FN(fetch_or)(T_AT *a, T_VAL v, int ord)  { T_VAL old = a->v; (void)ord; a->v = (T_VAL)(old | v); return old; }
T_VAL FN(fetch_xor)(T_AT *a, T_VAL v, int ord) { T_VAL old = a->v; (void)ord; a->v = (T_VAL)(old ^ v); return old; }
int FN(is_lock_free)(void) { return 1; }
