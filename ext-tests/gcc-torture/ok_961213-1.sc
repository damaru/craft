// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961213-1.c
// tags: portable c89 needs-libc
// c-note: The array parameter decays to ptr c_uint. Dereferences
// c-note: and indexing through the pointer parameters are inside
// c-note: unsafe (v is aliased to a local pointer for the stores).
// c-note: sizeof(ar)/sizeof(ar[0]) becomes the type form
// c-note: sizeof([5]c_uint)/sizeof(c_uint), widened to i32.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(v: ptr c_ulonglong, n: i32, a: ptr c_uint, b: i32) -> i32 {
    var cnt: i32 = 0;
    unsafe {
        var vp: ptr c_ulonglong = v;
        var ap: ptr c_uint = a;
        *vp = 0;
        for (cnt = 0; cnt < n; cnt += 1) {
            *vp = (*vp * (b as c_ulonglong)) + (ap[cnt as usize] as c_ulonglong);
        }
    }
    return n;
}
fn main() -> i32 {
    var res: i32 = 0;
    var ar: [5]c_uint = [10, 11, 12, 13, 14];
    var v: c_ulonglong = 0;
    var exp: c_ulonglong = (10 as c_ulonglong) * (65536 as c_ulonglong) + (48350 as c_ulonglong);
    res = g((&v) as ptr c_ulonglong, (sizeof([5]c_uint) / sizeof(c_uint)) as i32, (&ar[0]) as ptr c_uint, 16);
    if (v != exp) {
        abort();
    }
    exit(0);
    return 0;
}
