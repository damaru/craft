// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84195.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the deprecated attribute (whose message is the MSG macro) is
// c-note: dropped with the macro definition: it is a diagnostic-only
// c-note: annotation with no SafeC equivalent and does not change code.
fn f(i: i32) -> i32 {
    var r: i32 = if ((0) != 0) { i } else { 0 };
    return r;
}
