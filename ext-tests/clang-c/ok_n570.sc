// source: refs/rust/src/llvm-project/clang/test/C/C99/n570.c
// tags: conformance c99
// review: ok
// c-note: upstream WG14 N570 (empty macro arguments): token-pasting
// xglue(TEN,U/I/L) glues 10 with u / (nothing) / L to form 10u / 10 /
// 10L. SafeC has no preprocessor or ## pasting and no suffix literals,
// so the pasted results are written directly as typed item-level consts:
// u is c_uint = 10, i is i32 = 10, l is c_long = 10. The -E FileCheck
// preprocessing output and the _Static_asserts have no SafeC form;
// they become runtime checks in main. main is added (upstream C has
// none).
const u570: c_uint = 10;

const i570: i32 = 10;

const l570: c_long = 10;

fn main() -> i32 {
    var bad: i32 = 0;
    if (u570 != 10) { bad += 1; }
    if (i570 != 10) { bad += 1; }
    if (l570 != 10) { bad += 1; }
    return bad;
}
