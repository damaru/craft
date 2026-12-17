// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44941.c
// tags: portable c89
// c-note: bar(*(struct S*)&i) type-puns an int as the empty struct S;
// c-note: an empty struct has no fields to observe, so a zero empty
// c-note: struct value is passed instead.
struct S {
}
extern "C" {
    fn bar(s: S) -> void;
}
fn foo(i: i32) -> void {
    var sv: S = S { };
    bar(sv);
}
