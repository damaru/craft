// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070905-1.c
// tags: portable c89 gcc-ext
// c-note: f1..f4 are declared extern "C"; __attribute__((always_inline))
// c-note: and the volatile qualifier on baz's parameter are dropped.
// c-note: __builtin_constant_p(x) with a runtime x takes the f4 branch,
// c-note: so the ternary is sequenced to call f4. The missing return in
// c-note: bar is added as return 0. The assignment in foo's while
// c-note: condition is sequenced before and inside the loop.
struct S {
    bits: [1]c_ulong
}
extern "C" {
    fn f1(x: i32, bits: ptr c_ulong) -> void;
    fn f2() -> i32;
    fn f3(x: i32, bits: ptr c_ulong) -> i32;
    fn f4(x: i32, bits: ptr c_ulong) -> i32;
}
fn baz(x: i32, y: ptr S) -> void {
    var bp: ptr c_ulong = null;
    unsafe {
        bp = (&((*y).bits[0 as usize])) as ptr c_ulong;
    }
    f1(x, bp);
}
fn bar(x: i32, y: ptr S) -> i32 {
    var n: i32 = 0;
    var r: i32 = 0;
    var bp: ptr c_ulong = null;
    unsafe {
        bp = (&((*y).bits[0 as usize])) as ptr c_ulong;
    }
    r = f4(x, bp);
    if (r != 0) {
        baz(x, y);
    }
    n = f2();
    while (n < 8) {
        f3(n, bp);
        n = f2();
    }
    return 0;
}
fn foo(x: i32, var y: i32) -> void {
    var m: S = S { bits: [0, ..] };
    y = bar(x, (&m) as ptr S);
    while (y >= 0) {
        y = bar(x, (&m) as ptr S);
    }
}
