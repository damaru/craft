// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr46909-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attribute is dropped; the i loop value is cast
// c-note: to c_uint for foo as C converts it; (i == 4) as a value
// c-note: is staged into an i32 temporary.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> i32 {
    var a1: bool = x == (4 as c_uint) || x == (6 as c_uint);
    var a2: bool = x == (2 as c_uint) || x == (6 as c_uint);
    if (!a1 || a2) {
        return 1;
    }
    return -1;
}
fn main() -> i32 {
    for (var i: i32 = -10; i < 10; i += 1) {
        var e1: i32 = ((i == 4) as i32);
        var exp: i32 = 1 - 2 * e1;
        if (foo(i as c_uint) != exp) {
            abort();
        }
    }
    return 0;
}
