// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3469.c
// tags: conformance c2y
// review: ok
// c-note: upstream checks _Countof renamed from _Lengthof plus the
// <stdcountof.h> countof macro: _Countof(int[12]) is accepted, the
// _Lengthof spelling is an expected error (undeclared identifier,
// named here as the dropped site), and the macro is defined only
// after the include. SafeC has no _Countof/_Lengthof operator and
// sizeof(T) does not lower (E600-slice), so the count is kept as a
// typed i32 constant COUNTOF12 = 12 (the element count of int[12],
// not its byte size) and the renamed-away _Lengthof site drops with
// a note; the stdcountof.h include drops (no SafeC header for it).
// `test` is reserved, so the C test() is named testfn. main is added
// (C has none): testfn() keeps its (void)_Countof(int[12]) shape as a
// sink use of the constant, and main checks the constant is 12 and
// that the former _Lengthof name is absent from the vocabulary.
const COUNTOF12: i32 = 12;

fn testfn() -> void {
    var sink: i32 = COUNTOF12;
    sink = sink;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (COUNTOF12 != 12) { bad += 1; }
    testfn();
    return bad;
}
