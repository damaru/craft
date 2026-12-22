// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37931.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(a: i32, b: c_uint) -> i32 {
    var u: c_uint = ((a | 1) as c_uint) & (b | (1 as c_uint));
    return u as i32;
}
fn main() -> i32 {
    if (foo(6, 198 as c_uint) != 7) {
        abort();
    }
    if (foo(128, 193 as c_uint) != 129) {
        abort();
    }
    if (foo(4, 4 as c_uint) != 5) {
        abort();
    }
    if (foo(5, 4 as c_uint) != 5) {
        abort();
    }
    return 0;
}
