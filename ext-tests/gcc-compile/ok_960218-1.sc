// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960218-1.c
// tags: portable c89 needs-cpp
// c-note: the identity macro X(x) is expanded by hand; the trailing
// c-note: comments inside the call are dropped (they comment out the
// c-note: rest of the would-be argument in the lexer test).
fn main() -> i32 {
    return 0;
}
