#ifndef SC_SAFEC_THREAD_CONF_H
#define SC_SAFEC_THREAD_CONF_H

#define SC_THREAD_PARALLEL 0
#define SC_HAS_CLOCK 1
#define SC_HAS_LOCK_FREE_ATOMIC64 1

#define SC_SCOPE_SIZE 160
#define SC_TASK_SIZE 128
#define SC_MUTEX_SIZE 32
#define SC_RWLOCK_SIZE 48
#define SC_COND_SIZE 32
#define SC_ATOMIC8_SIZE 1
#define SC_ATOMIC16_SIZE 2
#define SC_ATOMIC32_SIZE 4
#define SC_ATOMIC64_SIZE 8
typedef char sc_thread_conf_marker[1];


#endif
