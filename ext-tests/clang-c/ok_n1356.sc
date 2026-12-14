// source: refs/rust/src/llvm-project/clang/test/C/C11/n1356.c
// tags: conformance c11
// review: ok
// c-note: upstream expects no diagnostics on the supported configuration
// (`__BOOL_WIDTH__ >= __CHAR_BIT__`): struct S { _Bool b : __CHAR_BIT__; }
// must compile. SafeC has no bit-fields and bool locals do not lower
// (i32 0/1), so the bit-field becomes a plain i32 field holding the width
// check: b is the i32 value 8 (`__CHAR_BIT__`), i.e. the valid 8-wide
// _Bool kept as its width in an i32. main is added (C has none) and checks
// the field equals 8.
struct S1356 {
    b: i32,
}

fn main() -> i32 {
    var s: S1356 = S1356 { b: 8 };
    if (s.b != 8) { return 1; }
    return 0;
}
