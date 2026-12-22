// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr46909-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attribute is dropped; the || chain is staged
// c-note: into bool temporaries (pure terms); (i == k) values are
// c-note: staged into i32 temporaries for the expected value.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    var a1: bool = x != 0 && x != 13;
    var a2: bool = a1 || x == 5;
    var a3: bool = a2 || x == 20;
    if (a3) {
        return 1;
    }
    return -1;
}
fn main() -> i32 {
    for (var i: i32 = -10; i < 30; i += 1) {
        var e1: i32 = ((i == 0) as i32);
        var e2: i32 = ((i == 13) as i32);
        var exp: i32 = 1 - 2 * e1 - 2 * e2;
        if (foo(i) != exp) {
            abort();
        }
    }
    return 0;
}
