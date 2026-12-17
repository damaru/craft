// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020215-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the compound literal becomes a struct value; the parameter is
// c-note: copied to a local because C increments s.i2 in the callee.
use libc = cinclude("stdlib.h");
struct S { i1: c_short, i2: c_long, i3: c_short }
fn foo(s: S) -> S {
    var t: S = s;
    t.i2 += 1;
    return t;
}
fn main() -> i32 {
    var s: S = foo(S { i1: 1000 as c_short, i2: 2000 as c_long, i3: 3000 as c_short });
    if (s.i1 != 1000 as c_short || s.i2 != 2001 as c_long || s.i3 != 3000 as c_short) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
