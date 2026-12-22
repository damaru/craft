// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000731-1.c
// tags: portable c89 needs-libc
// c-note: (void) foo() becomes a wildcard local so the call statement is
// c-note: kept; !(x >= 10) is written x < 10.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo() -> f64 {
    return 0.0;
}
fn do_sibcall() -> void {
    var _u: f64 = foo();
}
fn main() -> i32 {
    var x: f64 = 0.0;
    for (x = 0.0; x < 20.0; x += 1.0) {
        do_sibcall();
    }
    if (x < 10.0) {
        abort();
    }
    exit(0);
    return 0;
}
