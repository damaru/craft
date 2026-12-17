// source: refs/tinycc/tests/tests2/106_versym.c
// tags: portable c99 needs-libc
// run: ok
// c-note: pthread.h is not in the cinclude set, so the four pthread
// c-note: calls are extern "C" decls taking ptr void. The opaque
// c-note: pthread_condattr_t/pthread_cond_t objects are spelled as
// c-note: [8]c_ulonglong storage (64 bytes covers the glibc types,
// c-note: 8-byte aligned). PTHREAD_PROCESS_SHARED is 1 on Linux/glibc.
use io = cinclude("stdio.h");
extern "C" {
    fn pthread_condattr_init(p: ptr void) -> c_int;
    fn pthread_condattr_setpshared(p: ptr void, shared: c_int) -> c_int;
    fn pthread_cond_init(c: ptr void, a: ptr void) -> c_int;
    fn pthread_condattr_destroy(p: ptr void) -> c_int;
}
fn main() -> i32 {
    var ret: c_int = 0 as c_int;
    var attr: [8]c_ulonglong = [0, ..];
    var cond: [8]c_ulonglong = [0, ..];
    pthread_condattr_init((&attr[0]) as ptr void);
    pthread_condattr_setpshared((&attr[0]) as ptr void, 1 as c_int);
    ret = pthread_cond_init((&cond[0]) as ptr void, (&attr[0]) as ptr void);
    var rs: str = "ok";
    if (ret != (0 as c_int)) {
        rs = "fail";
    }
    io.printf("%s\n", rs);
    pthread_condattr_destroy((&attr[0]) as ptr void);
    return 0;
}
