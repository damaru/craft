// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030307-1.c
// tags: portable c99 needs-libc
// c-note: C prototype of fcntl_lock dropped; long long parameters are
// c-note: c_longlong.
extern "C" {
    fn abort() diverges;
}
fn fcntl_lock(fd: i32, op: i32, offset: c_longlong, count: c_longlong, typ: i32) -> i32 {
    return typ;
}
fn vfswrap_lock(fsp: ptr c_char, fd: i32, op: i32, offset: c_longlong, count: c_longlong, typ: i32) -> i32 {
    return fcntl_lock(fd, op, offset, count, typ);
}
fn main() -> i32 {
    if (vfswrap_lock(null, 1, 2, 3, 4, 5) != 5) {
        abort();
    }
    return 0;
}
