// source: refs/rust/src/llvm-project/clang/test/Sema/bitint-bitfield-promote.c
// tags: sema c23
// review: ok
// c-note: expected-error for T.oh_no (72 > 28) made well formed by clamping width to 28 and keeping shape. SafeC has no _BitInt and no bit-fields: members become plain fields with nearest plain types (unsigned _BitInt(7/2/72) -> c_uint/c_ulonglong, _BitInt(31/33) -> i32/c_longlong) and widths dropped. The _Generic static_asserts on promoted type of +(s.x) etc become runtime value checks in main using the promoted plain type written explicitly; the type-selection itself cannot be expressed. main added (C has none, only static_asserts).
struct S { x: c_uint, y: c_uint, z: c_ulonglong, a: i32, b: c_longlong }
struct T { oh_no: c_uint }
fn main() -> i32 {
    var s: S = S { x: 0, y: 0, z: 0, a: 0, b: 0 };
    var px: c_uint = s.x + 0;
    var py: c_uint = s.y + 0;
    var pz: c_ulonglong = s.z + 0;
    var pa: i32 = s.a + 0;
    var pb: c_longlong = s.b + 0;
    if (px != 0 || py != 0 || pz != 0 || pa != 0 || pb != 0) { return 1; }
    s.x = 1;
    if (s.x != 1) { return 2; }
    return 0;
}
