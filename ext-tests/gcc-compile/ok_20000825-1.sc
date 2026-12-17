// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000825-1.c
// tags: portable c89 gcc-ext
// c-note: typedefs s32/s64/u32/u64 are spelled i32/c_long/c_uint/c_ulong
// c-note: directly (u32/u64 as alias names collide with prelude types,
// c-note: E209). Parameters named var are renamed v/varp; good's
// c-note: parameter is a var parameter (assigned). extern __inline__
// c-note: on foobar is dropped.
fn foobar(logmask: i32) -> c_uint {
    var v: i32 = 1 << logmask;
    var ret: c_uint = (~v) as c_uint;
    return ret;
}
fn good(var v: c_uint) -> c_uint {
    v = foobar(0);
    return v;
}
fn fails(varp: ptr c_uint) -> c_uint {
    var tmp: c_uint = 0;
    unsafe {
        *varp = foobar(0);
        tmp = *varp;
    }
    return tmp;
}
