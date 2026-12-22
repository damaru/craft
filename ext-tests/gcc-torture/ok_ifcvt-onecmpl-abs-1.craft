// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ifcvt-onecmpl-abs-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. The parameter is declared
// c-note: var because C assigns to it.
extern "C" {
    fn abort() -> void;
}
fn foo(var n: i32) -> i32 {
    if (n < 0) {
        n = ~n;
    }
    return n;
}
fn main() -> i32 {
    if (foo(-1) != 0) {
        abort();
    }
    return 0;
}
