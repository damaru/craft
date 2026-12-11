// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19990228-1.c
// tags: portable needs-cpp
// c-note: a dg-do preprocess regression test (core dumps and "# line"
// markers in the middle of the line). The function-like macro
// foo(string, arg) expands to bar(2, string, arg); its invocation passes a
// string argument written over 11 backslash-continued lines, but every
// backslash-newline splice contributes nothing, so the argument is the
// empty string "", plus NULL. SafeC has no preprocessor, so the macro
// becomes a plain fn forwarding to bar, which C only implicitly declares
// (int bar()) and is spelled extern "C" here. The file-scope call stays an
// item-level call; NULL becomes a null-annotated ptr void dn (a var, since
// null has no compile-time spelling, E601) because a bare null argument
// aborts the checker (E399); the scan-file-not check on the preprocessed
// output has no SafeC counterpart. The C file has no main, so none is added.

extern "C" {
    fn bar(a: c_int, s: str, p: ptr void) -> c_int;
}
fn foo(string: str, arg: ptr void) -> c_int {
    return bar(2, string, arg);
}
var dn: ptr void = null;
foo("", dn);