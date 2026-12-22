#ifndef SC_CRAFT_THREAD_H
#define SC_CRAFT_THREAD_H

#include "craft_base.h"
#include "craft_thread_conf.h"

#define SC_THREAD_ABI 1

extern const int sc_thread_abi_1;

typedef union { unsigned char bytes[SC_SCOPE_SIZE]; sc_max_align_t align; } sc_scope_t;
typedef union { unsigned char bytes[SC_TASK_SIZE]; sc_max_align_t align; } sc_task_t;
typedef union { unsigned char bytes[SC_MUTEX_SIZE]; sc_max_align_t align; } sc_mutex_t;
typedef union { unsigned char bytes[SC_RWLOCK_SIZE]; sc_max_align_t align; } sc_rwlock_t;
typedef union { unsigned char bytes[SC_COND_SIZE]; sc_max_align_t align; } sc_cond_t;
typedef union { uint8_t v; unsigned char bytes[SC_ATOMIC8_SIZE]; sc_max_align_t align; } sc_atomic8_t;
typedef union { uint16_t v; unsigned char bytes[SC_ATOMIC16_SIZE]; sc_max_align_t align; } sc_atomic16_t;
typedef union { uint32_t v; unsigned char bytes[SC_ATOMIC32_SIZE]; sc_max_align_t align; } sc_atomic32_t;
typedef union { uint64_t v; unsigned char bytes[SC_ATOMIC64_SIZE]; sc_max_align_t align; } sc_atomic64_t;
typedef struct sc_chan sc_chan_t;

#define SC_OK 0
#define SC_CANCELLED 1
#define SC_CLOSED 2
#define SC_BUSY 3
#define SC_TIMEOUT 4
#define SC_NOMEM 5

#define SC_RELAXED 0
#define SC_ACQUIRE 1
#define SC_RELEASE 2
#define SC_ACQ_REL 3
#define SC_SEQ_CST 4

#define SC_ARM_RECV 1
#define SC_ARM_SEND 2

#define SC_SELECT_TIMEOUT (-1)
#define SC_SELECT_CANCELLED (-2)
#define SC_SELECT_DEFAULT (-3)

#define SC_MUTEX_INIT  {{0}}
#define SC_RWLOCK_INIT {{0}}
#define SC_COND_INIT   {{0}}
#define SC_SCOPE_INIT  {{0}}
#define SC_ATOMIC8_INIT(v)  {(uint8_t)(v)}
#define SC_ATOMIC16_INIT(v) {(uint16_t)(v)}
#define SC_ATOMIC32_INIT(v) {(uint32_t)(v)}
#define SC_ATOMIC64_INIT(v) {(uint64_t)(v)}

typedef void (*sc_task_fn)(void *env);
typedef struct { int kind; sc_chan_t *chan; void *buf; int status; } sc_select_arm;

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms);
void sc_scope_cancel(sc_scope_t *s);
void sc_scope_exit(sc_scope_t *s);

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env);
/* Compiler-owned task handle box used by generated Task(s, R) values. */
typedef struct sc_task_box { sc_task_t task; void *result; int done; } sc_task_box_t;
int sc_task_join(sc_task_t *t);
void sc_task_cancel(sc_task_t *t);

int sc_checkpoint(void);
int sc_sleep_ms(uint64_t ms);
void sc_thread_init(void);

int sc_mutex_lock(sc_mutex_t *m);
int sc_mutex_lock_nc(sc_mutex_t *m);
int sc_mutex_trylock(sc_mutex_t *m);
void sc_mutex_unlock(sc_mutex_t *m);
void sc_mutex_destroy(sc_mutex_t *m);

int sc_rwlock_read(sc_rwlock_t *l);
int sc_rwlock_write(sc_rwlock_t *l);
int sc_rwlock_read_nc(sc_rwlock_t *l);
int sc_rwlock_write_nc(sc_rwlock_t *l);
int sc_rwlock_try_read(sc_rwlock_t *l);
int sc_rwlock_try_write(sc_rwlock_t *l);
void sc_rwlock_read_unlock(sc_rwlock_t *l);
void sc_rwlock_write_unlock(sc_rwlock_t *l);
void sc_rwlock_destroy(sc_rwlock_t *l);

int sc_cond_wait(sc_cond_t *c, sc_mutex_t *m);
int sc_cond_wait_timeout(sc_cond_t *c, sc_mutex_t *m, uint64_t ms);
void sc_cond_notify_one(sc_cond_t *c);
void sc_cond_notify_all(sc_cond_t *c);
void sc_cond_destroy(sc_cond_t *c);

void sc_atomic_fence(int ord);

uint8_t sc_atomic8_load(const sc_atomic8_t *a, int ord);
void sc_atomic8_store(sc_atomic8_t *a, uint8_t v, int ord);
uint8_t sc_atomic8_swap(sc_atomic8_t *a, uint8_t v, int ord);
int sc_atomic8_cas(sc_atomic8_t *a, uint8_t *expected, uint8_t desired, int ok, int fail);
uint8_t sc_atomic8_fetch_add(sc_atomic8_t *a, uint8_t v, int ord);
uint8_t sc_atomic8_fetch_sub(sc_atomic8_t *a, uint8_t v, int ord);
uint8_t sc_atomic8_fetch_and(sc_atomic8_t *a, uint8_t v, int ord);
uint8_t sc_atomic8_fetch_or(sc_atomic8_t *a, uint8_t v, int ord);
uint8_t sc_atomic8_fetch_xor(sc_atomic8_t *a, uint8_t v, int ord);
int sc_atomic8_is_lock_free(void);

uint16_t sc_atomic16_load(const sc_atomic16_t *a, int ord);
void sc_atomic16_store(sc_atomic16_t *a, uint16_t v, int ord);
uint16_t sc_atomic16_swap(sc_atomic16_t *a, uint16_t v, int ord);
int sc_atomic16_cas(sc_atomic16_t *a, uint16_t *expected, uint16_t desired, int ok, int fail);
uint16_t sc_atomic16_fetch_add(sc_atomic16_t *a, uint16_t v, int ord);
uint16_t sc_atomic16_fetch_sub(sc_atomic16_t *a, uint16_t v, int ord);
uint16_t sc_atomic16_fetch_and(sc_atomic16_t *a, uint16_t v, int ord);
uint16_t sc_atomic16_fetch_or(sc_atomic16_t *a, uint16_t v, int ord);
uint16_t sc_atomic16_fetch_xor(sc_atomic16_t *a, uint16_t v, int ord);
int sc_atomic16_is_lock_free(void);

uint32_t sc_atomic32_load(const sc_atomic32_t *a, int ord);
void sc_atomic32_store(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_swap(sc_atomic32_t *a, uint32_t v, int ord);
int sc_atomic32_cas(sc_atomic32_t *a, uint32_t *expected, uint32_t desired, int ok, int fail);
uint32_t sc_atomic32_fetch_add(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_fetch_sub(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_fetch_and(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_fetch_or(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_fetch_xor(sc_atomic32_t *a, uint32_t v, int ord);
int sc_atomic32_is_lock_free(void);

uint64_t sc_atomic64_load(const sc_atomic64_t *a, int ord);
void sc_atomic64_store(sc_atomic64_t *a, uint64_t v, int ord);
uint64_t sc_atomic64_swap(sc_atomic64_t *a, uint64_t v, int ord);
int sc_atomic64_cas(sc_atomic64_t *a, uint64_t *expected, uint64_t desired, int ok, int fail);
uint64_t sc_atomic64_fetch_add(sc_atomic64_t *a, uint64_t v, int ord);
uint64_t sc_atomic64_fetch_sub(sc_atomic64_t *a, uint64_t v, int ord);
uint64_t sc_atomic64_fetch_and(sc_atomic64_t *a, uint64_t v, int ord);
uint64_t sc_atomic64_fetch_or(sc_atomic64_t *a, uint64_t v, int ord);
uint64_t sc_atomic64_fetch_xor(sc_atomic64_t *a, uint64_t v, int ord);
int sc_atomic64_is_lock_free(void);

int sc_chan_new(sc_chan_t **out, size_t elem_size, size_t elem_align, size_t cap);
int sc_chan_send(sc_chan_t *c, const void *elem);
int sc_chan_recv(sc_chan_t *c, void *out);
int sc_chan_try_recv(sc_chan_t *c, void *out);
void sc_chan_close(sc_chan_t *c);
void sc_chan_free(sc_chan_t *c);

int sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default);
int sc_select_biased(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default);

int sc_task_cancelled(void);
int64_t sc_task_budget_ms(void);
int sc_task_on_cancel(void (*hook)(void *), void *arg);
void sc_task_off_cancel(void);
void **sc_task_slot(void);
void sc_task_slot_dtor(void (*dtor)(void *));

#endif
