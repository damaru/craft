// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040708-1.c
// tags: portable c89
// c-note: extern const method tables given zero var definitions
// c-note: (extern globals cannot be declared without storage in
// c-note: SafeC). (20000+50000)+23 folded to 70023. Enum members
// c-note: qualified. The C default arm (return 70023) dropped: the
// c-note: SafeC match is already exhaustive over the enum (E303).
// c-note: The missing return in apr_proc_mutex_defname
// c-note: added as return null. The string literal result is a named
// c-note: str const returned via raw_ptr inside unsafe.
enum apr_lockmech_e {
    APR_LOCK_FCNTL,
    APR_LOCK_FLOCK,
    APR_LOCK_SYSVSEM,
    APR_LOCK_PROC_PTHREAD,
    APR_LOCK_POSIXSEM,
    APR_LOCK_DEFAULT
}
struct apr_proc_mutex_unix_lock_methods_t {
    flags: c_uint,
    name: ptr const c_char
}
var apr_proc_mutex_unix_sysv_methods: apr_proc_mutex_unix_lock_methods_t = apr_proc_mutex_unix_lock_methods_t { flags: 0, name: null };
var apr_proc_mutex_unix_proc_pthread_methods: apr_proc_mutex_unix_lock_methods_t = apr_proc_mutex_unix_lock_methods_t { flags: 0, name: null };
var apr_proc_mutex_unix_fcntl_methods: apr_proc_mutex_unix_lock_methods_t = apr_proc_mutex_unix_lock_methods_t { flags: 0, name: null };
struct apr_proc_mutex_t {
    inter_meth: ptr const apr_proc_mutex_unix_lock_methods_t,
    curr_locked: i32,
    fname: ptr c_char
}
const unknown_str: str = "unknown";
fn proc_mutex_choose_method(new_mutex: ptr apr_proc_mutex_t, mech: apr_lockmech_e) -> i32 {
    match (mech) {
        apr_lockmech_e.APR_LOCK_FCNTL => {
            unsafe {
                (*new_mutex).inter_meth = (&apr_proc_mutex_unix_fcntl_methods) as ptr const apr_proc_mutex_unix_lock_methods_t;
            }
        }
        apr_lockmech_e.APR_LOCK_FLOCK => {
            return 70023;
        }
        apr_lockmech_e.APR_LOCK_SYSVSEM => {
            unsafe {
                (*new_mutex).inter_meth = (&apr_proc_mutex_unix_sysv_methods) as ptr const apr_proc_mutex_unix_lock_methods_t;
            }
        }
        apr_lockmech_e.APR_LOCK_POSIXSEM => {
            return 70023;
        }
        apr_lockmech_e.APR_LOCK_PROC_PTHREAD => {
            unsafe {
                (*new_mutex).inter_meth = (&apr_proc_mutex_unix_proc_pthread_methods) as ptr const apr_proc_mutex_unix_lock_methods_t;
            }
        }
        apr_lockmech_e.APR_LOCK_DEFAULT => {
            unsafe {
                (*new_mutex).inter_meth = (&apr_proc_mutex_unix_proc_pthread_methods) as ptr const apr_proc_mutex_unix_lock_methods_t;
            }
        }
    }
    return 0;
}
fn apr_proc_mutex_defname() -> ptr const c_char {
    var mutex: apr_proc_mutex_t = apr_proc_mutex_t { inter_meth: null, curr_locked: 0, fname: null };
    if (proc_mutex_choose_method((&mutex) as ptr apr_proc_mutex_t, apr_lockmech_e.APR_LOCK_DEFAULT) != 0) {
        unsafe {
            return (raw_ptr(unknown_str) as ptr const c_char);
        }
    }
    return null;
}
