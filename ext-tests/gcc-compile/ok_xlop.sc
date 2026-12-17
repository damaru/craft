// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xlop.c
// tags: portable c89
// c-note: K&R parameter a normalized to a typed fn parameter; the
// c-note: undeclared bar() is declared extern returning i32. The
// c-note: do-while is rewritten as while (true) with a break when
// c-note: the condition fails.
extern "C" {
    fn bar() -> i32;
}

fn foo(var a: i32) -> i32 {
    var b: i32 = 0;
    while (true) {
        b = bar();
        a = b - 10;
        if (!(a > 10)) { break; }
    }
    return a;
}
