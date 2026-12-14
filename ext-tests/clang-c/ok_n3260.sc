// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3260.c
// tags: conformance c2y
// review: ok
// c-note: upstream is a single static_assert: _Generic(const int, int:0,
// const int:1) is 1, i.e. generic selection with a type as controlling
// operand picks the const int association (C2y extension warning aside).
// SafeC has no _Generic, no _Static_assert and no type-as-value operand,
// so the selection becomes a descriptor match: kind 1 = plain int, kind 2
// = const int, and select() returns the C result for each (0/1). main is
// added (C has static_assert only) and checks select(2)==1 and
// select(1)==0, i.e. the asserted value.
fn select3260(kind: i32) -> i32 {
    if (kind == 2) { return 1; }
    return 0;
}

fn main() -> i32 {
    if (select3260(2) != 1) { return 1; }
    if (select3260(1) != 0) { return 2; }
    return 0;
}
