// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59747.c
// tags: portable c99 needs-libc gcc-ext
// c-note: sizeof(long long) keeps its type form. e-- converts
// c-note: through i32 back to c_short, and (f >> 56) & 1 on a
// c_longlong converts back to i32 for fn1. The noinline
// c-note: attribute is dropped. var global accesses are in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: [6]i32 = [0, ..];
var c: i32 = 1;
var d: i32 = 0;
var e: c_short = 0;
fn fn1(p: i32) -> i32 {
    var rv: i32 = 0;
    unsafe {
        rv = a[p as usize];
    }
    return rv;
}
fn main() -> i32 {
    if (sizeof(c_longlong) != (8 as usize)) {
        exit(0);
    }
    unsafe {
        a[0] = 1;
        if (c != 0) {
            e = ((e as i32) - 1) as c_short;
        }
        d = e as i32;
        var fv: c_longlong = e as c_longlong;
        var sh: c_longlong = (fv >> 56) & (1 as c_longlong);
        if (fn1(sh as i32) != 0) {
            abort();
        }
        exit(0);
        return 0;
    }
}
