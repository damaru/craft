// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071108-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the function test is renamed testf (test is a reserved name in
// c-note: SafeC); __attribute__((noinline)) is dropped;
// c-note: __builtin_memset becomes memset from cinclude <string.h>;
// c-note: foo's static struct S becomes the file-scope var sg; all
// c-note: pointer field work is inside unsafe; a and b are
// c-note: zero-initialised (only their addresses are used).
use strs = cinclude("string.h");
struct S {
    s1: ptr void,
    s2: ptr void,
    s3: c_uchar,
    s4: c_uchar,
    s5: c_uchar,
}
var sg: S = S { s1: null, s2: null, s3: 0 as c_uchar, s4: 0 as c_uchar, s5: 0 as c_uchar };
extern "C" {
    fn abort() -> void;
}
fn foo() -> ptr S {
    unsafe {
        return (&sg) as ptr S;
    }
}
fn bar() -> ptr void {
    return null;
}
fn testf(a: ptr void, b: ptr void) -> ptr S {
    var q: S = S { s1: null, s2: null, s3: 0 as c_uchar, s4: 0 as c_uchar, s5: 0 as c_uchar };
    var p: ptr S = null;
    unsafe {
        p = foo();
        if (p == null) {
            p = (&q) as ptr S;
            strs.memset(p as ptr void, 0, sizeof(S));
        }
        (*p).s1 = a;
        (*p).s2 = b;
        if (p == ((&q) as ptr S)) {
            p = null;
        }
        return p;
    }
}
fn main() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var z: ptr S = null;
    unsafe {
        z = testf((&a) as ptr void, (&b) as ptr void);
        if (z == null || (*z).s1 != ((&a) as ptr void) || (*z).s2 != ((&b) as ptr void) || (*z).s3 != (0 as c_uchar) || (*z).s4 != (0 as c_uchar)) {
            abort();
        }
    }
    return 0;
}
