// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr102134.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the u64 typedef spells c_ulonglong directly (a type
// c-note: alias named u64 collides with a prelude type);
// c-note: __builtin_abort becomes abort. b is a var parameter
// c-note: (reassigned); *r is written through a local ptr copy
// c-note: in unsafe; the global g is read in unsafe.
var g_g: c_ulonglong = 0;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(a: c_ulonglong, var b: c_ulonglong, c: c_ulonglong, r: ptr c_ulonglong) -> void {
    b = b * b;
    var gv: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        gv = g_g;
    }
    var sh: c_ulonglong = c & (63 as c_ulonglong);
    var inner: c_ulonglong = (b >> sh) | ((b << sh) & gv);
    var x: c_ulonglong = ((a != (0 as c_ulonglong)) && (inner != (0 as c_ulonglong))) as c_ulonglong;
    var rp: ptr c_ulonglong = r;
    unsafe {
        *rp = x + a;
    }
}
fn main() -> i32 {
    var x: c_ulonglong = 0 as c_ulonglong;
    foo_fn(1 as c_ulonglong, 3000 as c_ulonglong, 0 as c_ulonglong, (&x) as ptr c_ulonglong);
    if (x != (2 as c_ulonglong)) {
        abort();
    }
    return 0;
}
