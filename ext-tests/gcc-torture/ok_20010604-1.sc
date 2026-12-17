// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010604-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: <stdbool.h> gives the bool type and true/false; _Bool params become
// c-note: bool; parameter f is renamed fp to avoid shadowing fn f.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(a: i32, b: i32, c: i32, d: bool, e: bool, fp: bool, g: c_char) -> i32 {
    if g != (1 as c_char) || !d || !e || !fp {
        abort();
    }
    return a + b + c;
}

fn main() -> i32 {
    if f(1, 2, -3, true, true, true, 1 as c_char) != 0 {
        abort();
    }
    exit(0);
    return 0;
}
