// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line3.c
// tags: portable needs-cpp
// c-note: dg-do compile (-Wwrite-strings); checks that diagnostic
// c-note: line numbers stay accurate after multi-line macro
// c-note: arguments substituted multiple times (one/two/four).
// c-note: SafeC has no preprocessor, so the macros are resolved
// c-note: by hand: each assignment is two concatenated string
// c-note: literals, bound in a named const for raw_ptr. The
// c-note: -Wwrite-strings const-discard warnings have no SafeC
// c-note: equivalent (str is immutable), so only the assignments
// c-note: translate. main is added via the C main returning 0.
extern "C" {
    fn abort() -> void;
}
const t0: str = "text";
const t1: str = "texttext";
const t2: str = "texttexttexttexttexttexttexttext";

fn main() -> i32 {
    var a: str = "";
    a = t0;
    a = t1;
    a = t1;
    a = t2;
    return 0;
}
