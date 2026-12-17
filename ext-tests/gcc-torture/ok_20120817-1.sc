// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120817-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline dropped. Typedef u64 renamed u64t (u64 is a SafeC primitive
// c-note: name) = c_ulonglong. Global foo renamed gfoo, read in unsafe; the
// c-note: wrap-around unsigned arithmetic reproduces 16.
type u64t = c_ulonglong;
var gfoo: c_ulong = 0 as c_ulong;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> u64t {
    unsafe {
        var fv: c_ulong = gfoo;
        var d: i32 = ((fv - (1 as c_ulong)) as i32);
        return (40 as u64t) + ((24 as u64t) * (d as u64t));
    }
}
fn main() -> i32 {
    if (f() != 16 as u64t) {
        abort();
    }
    exit(0);
    return 0;
}
