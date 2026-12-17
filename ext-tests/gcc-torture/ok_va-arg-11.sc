// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-11.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so foo
// c-note: takes the five trailing int arguments concretely
// c-note: (4, 3, 2, 1, 0 from the sole call); the four ignored
// c-note: va_arg reads are dropped and res is the fifth parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: i32, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32) -> i32 {
    return v4;
}
fn main() -> i32 {
    if (foo(5, 4, 3, 2, 1, 0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
