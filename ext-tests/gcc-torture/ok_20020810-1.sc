// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020810-1.c
// tags: portable c89 needs-libc
// c-note: struct tags A/R and the variable R share one namespace in SafeC,
// c-note: so the types are SA/SR and the variable keeps the name R; the
// c-note: brace-elided initialiser is written nested; global R reads are
// c-note: inside unsafe.
use libc = cinclude("stdlib.h");
struct SA { x: c_long }
struct SR { a: SA, b: SA }
var R: SR = SR { a: SA { x: 100 as c_long }, b: SA { x: 200 as c_long } };
fn f(r: SR) -> void {
    unsafe {
        if (r.a.x != R.a.x || r.b.x != R.b.x) {
            libc.abort();
        }
    }
}
fn g() -> SR {
    unsafe {
        return R;
    }
}
fn main() -> i32 {
    var r: SR = SR { a: SA { x: 0 }, b: SA { x: 0 } };
    unsafe {
        f(R);
    }
    r = g();
    unsafe {
        if (r.a.x != R.a.x || r.b.x != R.b.x) {
            libc.abort();
        }
    }
    return 0;
}
