// source: refs/c-testsuite/tests/single-exec/00089.c
// tags: portable c89
// review: ok
fn zero() -> i32 {
    return 0;
}
struct S { zerofunc: () -> i32 }
var s: S = S { zerofunc: zero };
fn anon() -> ptr S { unsafe {
    return (&s) as ptr S;
} }
type fty = () -> ptr S;
fn go() -> fty {
    return anon;
}
fn main() -> i32 { unsafe {
    return (*go()()).zerofunc();
} }
