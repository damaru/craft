// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010328-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the typedef chain (__u_long, __quad_t, __fsblkcnt_t, ...) is
// c-note: collapsed to the underlying c_* types and __extension__ is
// c-note: dropped; the __statfs64 prototype is dropped (definition only),
// c-note: and memcpy is declared in an extern "C" block via c99 spellings.
struct __fsid_t {
    __val: [2]i32,
}
struct statfs {
    f_type: i32,
    f_bsize: i32,
    f_blocks: c_ulong,
    f_bfree: c_ulong,
    f_bavail: c_ulong,
    f_files: c_ulong,
    f_ffree: c_ulong,
    f_fsid: __fsid_t,
    f_namelen: i32,
    f_spare: [6]i32,
}
struct statfs64 {
    f_type: i32,
    f_bsize: i32,
    f_blocks: c_longlong,
    f_bfree: c_longlong,
    f_bavail: c_longlong,
    f_files: c_ulonglong,
    f_ffree: c_ulonglong,
    f_fsid: __fsid_t,
    f_namelen: i32,
    f_spare: [6]i32,
}
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn __statfs(file: ptr const c_char, buf: ptr statfs) -> c_int;
}
fn __statfs64(file: ptr const c_char, buf: ptr statfs64) -> i32 {
    var buf32: statfs = statfs { f_type: 0 };
    if (__statfs(file, (&buf32) as ptr statfs) < (0 as c_int)) {
        return -1;
    }
    var dp: ptr void = null;
    var sp: ptr const void = null;
    unsafe {
        (*buf).f_type = buf32.f_type;
        (*buf).f_bsize = buf32.f_bsize;
        (*buf).f_blocks = buf32.f_blocks as c_longlong;
        (*buf).f_bfree = buf32.f_bfree as c_longlong;
        (*buf).f_bavail = buf32.f_bavail as c_longlong;
        (*buf).f_files = buf32.f_files as c_ulonglong;
        (*buf).f_ffree = buf32.f_ffree as c_ulonglong;
        (*buf).f_fsid = buf32.f_fsid;
        (*buf).f_namelen = buf32.f_namelen;
        dp = (&(*buf).f_spare[0]) as ptr void;
        sp = (&buf32.f_spare[0]) as ptr const void;
    }
    memcpy(dp, sp, sizeof([6]i32));
    return 0;
}