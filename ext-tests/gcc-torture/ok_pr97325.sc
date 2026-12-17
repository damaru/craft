// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97325.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_ffs is rewritten as a plain bit scan (1-based
// c-note: index of the least significant set bit, 0 if none) in
// c-note: ffs_fn; -(unsigned short)c is sequenced as a negated i32.
extern "C" {
    fn abort() -> void;
}
fn ffs_fn(x: i32) -> i32 {
    var r: i32 = 0;
    var ux: c_uint = x as c_uint;
    for (var i: i32 = 0; i < 32; i += 1) {
        if (((ux >> i) & (1 as c_uint)) != (0 as c_uint) && r == 0) {
            r = i + 1;
        }
    }
    return r;
}
fn foo(c: c_ulonglong) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (c != (0 as c_ulonglong)) {
        var t: i32 = 0 - ((c as c_ushort) as i32);
        r = ffs_fn(t) as c_ulonglong;
    }
    return r;
}
fn main() -> i32 {
    if (foo(2 as c_ulonglong) != (2 as c_ulonglong)) {
        abort();
    }
    return 0;
}
