// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr108064.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned(16) attributes on the local arrays are
// c-note: dropped (only values are compared); the noipa
// c-note: attribute is dropped; short spells c_short and the
// c-note: byte swap is computed in i32 then cast back.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(value: c_short) -> c_short {
    var v: i32 = value as i32;
    var r: i32 = ((v >> 8) & 0xff) | ((v & 0xff) << 8);
    return r as c_short;
}
fn bar_fn(d: ptr c_short, s: ptr const c_short) -> void {
    unsafe {
        var i: c_ulong = 0 as c_ulong;
        while (i < (4 as c_ulong)) {
            d[i] = foo_fn(s[i]);
            i = i + 1;
        }
    }
}
fn main() -> i32 {
    var a: [4]c_short = [255, 0, 0, 0];
    var b: [4]c_short = [0, ..];
    var c: [4]c_short = [0, ..];
    bar_fn((&b[0]) as ptr c_short, (&a[0]) as ptr const c_short);
    bar_fn((&c[0]) as ptr c_short, (&b[0]) as ptr const c_short);
    if (a[0] != c[0]) {
        abort();
    }
    return 0;
}
