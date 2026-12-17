// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39233.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; the int-to-pointer
// c-note: and pointer-to-int casts are in unsafe; the C short loop
// c-note: counter is kept as c_short with explicit casts.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr void) -> void {
    var pp: ptr void = p;
    var l: c_long = 0;
    unsafe {
        l = pp as c_long;
    }
    if (l < 0 || l > 6) {
        abort();
    }
}
fn main() -> i32 {
    var i: c_short = 6;
    while (i >= 0) {
        var pv: ptr void = null;
        unsafe {
            pv = (i as c_long) as ptr void;
        }
        foo(pv);
        i = ((i as i32) - 1) as c_short;
    }
    return 0;
}
