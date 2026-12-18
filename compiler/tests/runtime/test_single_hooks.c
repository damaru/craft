/* Runtime test for the minimal single-thread binding: ABI marker, the six
   cancellation hooks, status/ordering constants and all-zero initial storage
   (spec/bindings.md §2.2-2.4, §2.6). */

#include "rt.h"
#include "safec_thread.h"

static int hook_calls;

static void test_hook(void *arg)
{
    (void)arg;
    hook_calls++;
}

static void test_dtor(void *arg)
{
    (void)arg;
}

static int all_zero(const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    size_t i;

    for (i = 0; i < n; i++) {
        if (b[i] != 0)
            return 0;
    }
    return 1;
}

/* Static initializers from the header must be constant initializers and the
   non-atomic ones are all-zero. */
static sc_scope_t g_scope = SC_SCOPE_INIT;
static sc_mutex_t g_mutex = SC_MUTEX_INIT;
static sc_rwlock_t g_rwlock = SC_RWLOCK_INIT;
static sc_cond_t g_cond = SC_COND_INIT;
static sc_atomic8_t g_a8 = SC_ATOMIC8_INIT(0xA5u);
static sc_atomic16_t g_a16 = SC_ATOMIC16_INIT(0x1234u);
static sc_atomic32_t g_a32 = SC_ATOMIC32_INIT(0x89ABCDEFu);
static sc_atomic64_t g_a64 = SC_ATOMIC64_INIT(0x0123456789ABCDEFULL);
static sc_atomic8_t g_a8_zero = SC_ATOMIC8_INIT(0);
static sc_atomic16_t g_a16_zero = SC_ATOMIC16_INIT(0);
static sc_atomic32_t g_a32_zero = SC_ATOMIC32_INIT(0);
static sc_atomic64_t g_a64_zero = SC_ATOMIC64_INIT(0);

struct sc_align_max { char c; sc_max_align_t t; };
struct sc_align_scope { char c; sc_scope_t t; };
struct sc_align_task { char c; sc_task_t t; };
struct sc_align_mutex { char c; sc_mutex_t t; };
struct sc_align_rwlock { char c; sc_rwlock_t t; };
struct sc_align_cond { char c; sc_cond_t t; };
struct sc_align_a8 { char c; sc_atomic8_t t; };
struct sc_align_a16 { char c; sc_atomic16_t t; };
struct sc_align_a32 { char c; sc_atomic32_t t; };
struct sc_align_a64 { char c; sc_atomic64_t t; };

static void test_abi_and_constants(void)
{
    CHECK_EQ_INT(SC_THREAD_ABI, 1);
    CHECK_EQ_INT(sc_thread_abi_1, SC_THREAD_ABI);
    CHECK_EQ_INT(sc_thread_abi_1, 1);
    CHECK_EQ_INT(SC_THREAD_PARALLEL, 0);
    CHECK_EQ_INT(SC_HAS_CLOCK, 1);
    CHECK_EQ_INT(SC_HAS_LOCK_FREE_ATOMIC64, 1);

    CHECK_EQ_INT(SC_OK, 0);
    CHECK_EQ_INT(SC_CANCELLED, 1);
    CHECK_EQ_INT(SC_CLOSED, 2);
    CHECK_EQ_INT(SC_BUSY, 3);
    CHECK_EQ_INT(SC_TIMEOUT, 4);
    CHECK_EQ_INT(SC_NOMEM, 5);

    CHECK_EQ_INT(SC_RELAXED, 0);
    CHECK_EQ_INT(SC_ACQUIRE, 1);
    CHECK_EQ_INT(SC_RELEASE, 2);
    CHECK_EQ_INT(SC_ACQ_REL, 3);
    CHECK_EQ_INT(SC_SEQ_CST, 4);

    CHECK_EQ_INT(SC_ARM_RECV, 1);
    CHECK_EQ_INT(SC_ARM_SEND, 2);
    CHECK(SC_SELECT_TIMEOUT < 0);
    CHECK(SC_SELECT_CANCELLED < 0);
    CHECK(SC_SELECT_DEFAULT < 0);
}

static void test_storage(void)
{
    sc_task_t task_zero = {0};
    sc_atomic8_t a8 = {0};
    sc_atomic16_t a16 = {0};
    sc_atomic32_t a32 = {0};
    sc_atomic64_t a64 = {0};
    size_t max_align = offsetof(struct sc_align_max, t);

    CHECK(all_zero(&g_scope, sizeof g_scope));
    CHECK(all_zero(&g_mutex, sizeof g_mutex));
    CHECK(all_zero(&g_rwlock, sizeof g_rwlock));
    CHECK(all_zero(&g_cond, sizeof g_cond));
    CHECK(all_zero(&task_zero, sizeof task_zero));

    CHECK_EQ_U64(sizeof g_scope.bytes, SC_SCOPE_SIZE);
    CHECK_EQ_U64(sizeof task_zero.bytes, SC_TASK_SIZE);
    CHECK_EQ_U64(sizeof g_mutex.bytes, SC_MUTEX_SIZE);
    CHECK_EQ_U64(sizeof g_rwlock.bytes, SC_RWLOCK_SIZE);
    CHECK_EQ_U64(sizeof g_cond.bytes, SC_COND_SIZE);
    CHECK_EQ_U64(sizeof g_a8.bytes, SC_ATOMIC8_SIZE);
    CHECK_EQ_U64(sizeof g_a16.bytes, SC_ATOMIC16_SIZE);
    CHECK_EQ_U64(sizeof g_a32.bytes, SC_ATOMIC32_SIZE);
    CHECK_EQ_U64(sizeof g_a64.bytes, SC_ATOMIC64_SIZE);

    CHECK_EQ_U64(offsetof(struct sc_align_scope, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_task, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_mutex, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_rwlock, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_cond, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_a8, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_a16, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_a32, t), max_align);
    CHECK_EQ_U64(offsetof(struct sc_align_a64, t), max_align);

    CHECK_EQ_U64(g_a8.v, 0xA5u);
    CHECK_EQ_U64(g_a16.v, 0x1234u);
    CHECK_EQ_U64(g_a32.v, 0x89ABCDEFu);
    CHECK_EQ_U64(g_a64.v, 0x0123456789ABCDEFULL);
    CHECK_EQ_U64(g_a8_zero.v, 0);
    CHECK_EQ_U64(g_a16_zero.v, 0);
    CHECK_EQ_U64(g_a32_zero.v, 0);
    CHECK_EQ_U64(g_a64_zero.v, 0);

    CHECK_EQ_U64(a8.v, 0);
    CHECK_EQ_U64(a16.v, 0);
    CHECK_EQ_U64(a32.v, 0);
    CHECK_EQ_U64(a64.v, 0);
}

static void test_hooks(void)
{
    int marker = 42;
    void **slot;

    /* Main task defaults before any explicit initialisation. */
    CHECK_EQ_INT(sc_task_cancelled(), 0);
    CHECK_EQ_INT(sc_task_budget_ms(), -1);
    slot = sc_task_slot();
    CHECK(slot != NULL);
    CHECK(*slot == NULL);

    sc_thread_init();

    CHECK_EQ_INT(sc_task_cancelled(), 0);
    CHECK_EQ_INT(sc_task_budget_ms(), -1);
    slot = sc_task_slot();
    CHECK(slot != NULL);
    CHECK(*slot == NULL);

    *slot = &marker;
    CHECK(sc_task_slot() == slot);
    CHECK(*sc_task_slot() == &marker);

    CHECK_EQ_INT(sc_task_on_cancel(test_hook, &marker), SC_OK);
    CHECK_EQ_INT(sc_task_on_cancel(test_hook, NULL), SC_OK);
    sc_task_off_cancel();
    sc_task_off_cancel();
    CHECK_EQ_INT(hook_calls, 0);

    sc_task_slot_dtor(test_dtor);
    CHECK_EQ_INT(sc_task_cancelled(), 0);
    CHECK_EQ_INT(sc_task_budget_ms(), -1);
    CHECK(*sc_task_slot() == &marker);

    /* Re-initialising resets the main task's slot and hooks. */
    sc_thread_init();
    CHECK_EQ_INT(sc_task_cancelled(), 0);
    CHECK_EQ_INT(sc_task_budget_ms(), -1);
    CHECK(sc_task_slot() != NULL);
    CHECK(*sc_task_slot() == NULL);
    CHECK_EQ_INT(hook_calls, 0);
}

int main(void)
{
    test_abi_and_constants();
    test_storage();
    test_hooks();
    TEST_MAIN_END();
}
