// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44988.c
// tags: portable c89
// c-note: bar(*(struct S*)&i) type-puns an int as struct S (a single
// c-note: int field); spelled directly as S { i: i }.
struct S {
    i: i32
}
extern "C" {
    fn bar(s: S) -> void;
}
fn foo() -> void {
    var i: i32 = 0;
    var sv: S = S { i: i };
    bar(sv);
}
