// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/uuarg.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalized (implicit int parameters and
// c-note: return). The recursive foo() call passes no arguments in
// c-note: C; concretized here with zero arguments.
fn foo(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32) -> i32 {
    return foo(0, 0, 0, 0, 0, 0, 0, 0, 0) + i;
}
