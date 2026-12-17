// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140425-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; *l = 31 is in unsafe; the
// c-note: unsigned shift is done in c_uint before widening to c_ulong.
extern "C" {
    fn abort() -> void;
}
fn set(l: ptr c_ulong) -> void {
    unsafe {
        *l = 31;
    }
}
fn main() -> i32 {
    var l: c_ulong = 0;
    set((&l) as ptr c_ulong);
    var i: i32 = l as i32;
    var t: c_uint = (2 as c_uint) << (i as c_uint);
    l = t as c_ulong;
    if (l != 0) {
        abort();
    }
    return 0;
}
