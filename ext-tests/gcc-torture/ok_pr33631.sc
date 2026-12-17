// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33631.c
// tags: portable c89 needs-libc
// c-note: the anonymous union typedef pthread_mutex_t becomes a
// c-note: named union mutex_t, its member __lock is renamed lockv,
// c-note: and the anonymous struct becomes r_t. The designated
// c-note: initializer { .m = 0 } zero-fills c and sets the union.
extern "C" {
    fn abort() -> void;
}
union mutex_t {
    lockv: i32
}
struct r_t {
    c: i32,
    m: mutex_t
}
fn main() -> i32 {
    var r: r_t = r_t { c: 0, m: mutex_t { lockv: 0 } };
    if (r.c != 0) {
        abort();
    }
    return 0;
}
