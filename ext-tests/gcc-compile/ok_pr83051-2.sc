// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83051-2.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: bar is declared with an empty (unspecified-argument) prototype
// c-note: in C and calls itself with one argument; SafeC has no such
// c-note: prototype, so the call is concretized to bar(). The flatten
// c-note: attribute on foo is dropped, as are the dg options.
fn bar() -> void {
    bar();
}
fn foo() -> void {
    bar();
}
