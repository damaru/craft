#ifndef SC_CRAFT_THREAD_CONF_H
#define SC_CRAFT_THREAD_CONF_H

#define SC_THREAD_PARALLEL        1
#define SC_HAS_CLOCK              1
#define SC_HAS_LOCK_FREE_ATOMIC64 1

#define SC_SCOPE_SIZE    192
#define SC_TASK_SIZE     256
#define SC_MUTEX_SIZE     96
#define SC_RWLOCK_SIZE   192
#define SC_COND_SIZE     128

#define SC_ATOMIC8_SIZE    8
#define SC_ATOMIC16_SIZE   8
#define SC_ATOMIC32_SIZE   8
#define SC_ATOMIC64_SIZE   8

#endif
