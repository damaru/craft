// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40026.c
// tags: portable c89
// c-note: the compound literals are spelled as named aggregates.
// c-note: 0UL is the c_ulong literal 0.
struct S {
    bits: c_ulong
}
struct T {
    span: S,
    flags: i32
}
fn f(x: i32) -> T {
    var fl: i32 = if (x != 0) { 256 } else { 0 };
    return T { span: S { bits: 0 }, flags: fl };
}
