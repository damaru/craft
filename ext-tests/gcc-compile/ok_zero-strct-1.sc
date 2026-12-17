// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/zero-strct-1.c
// tags: portable c89
// c-note: the undeclared bar() is declared extern taking the empty
// c-note: struct; the implicit-int f becomes fn f() -> i32 with an
// c-note: explicit return 0 where C falls off the end.
struct empty_t { }

extern "C" {
    fn bar(x: empty_t) -> i32;
}

fn f() -> i32 {
    var i: empty_t = empty_t { };
    bar(i);
    return 0;
}
