// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40747.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; the ternary in foo
// c-note: becomes an if/else return.
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32) -> i32 {
    if (i < 4 && i >= 0) {
        return i;
    }
    return 4;
}
fn main() -> i32 {
    if (foo(0 - 1) != 4) { abort(); }
    if (foo(0) != 0) { abort(); }
    if (foo(1) != 1) { abort(); }
    if (foo(2) != 2) { abort(); }
    if (foo(3) != 3) { abort(); }
    if (foo(4) != 4) { abort(); }
    if (foo(5) != 4) { abort(); }
    return 0;
}
