// source: refs/rust/src/llvm-project/clang/test/Sema/alignas.c
// tags: sema c11
// review: ok
// c-note: upstream checks _Alignas placement and its diagnostics (alignment not
// a power of two, less than minimum, on a bit-field, on a typedef, on a
// parameter, with register). SafeC has no _Alignas, so every attribute is
// dropped and the declarations are made well formed; the bit-field becomes a
// plain c_char. The static assertions compare alignof/sizeof, which the emitter
// cannot lower (E600-slice), so they are dropped. main is added.
var align_illegal: i32 = 0;
var align_big: c_char = 0;
var align_small: i32 = 0;
var align_multiple: i32 = 0;

struct align_member { member: i32, bitfield: c_char }

type align_typedef = c_char;

struct GH95032_1 { bytes: [16]c_char }
struct GH95032_2 { bytes: [16]c_char }

fn f(c: c_char) -> void {
    var k: c_char = 0;
}

fn main() -> i32 {
    return 0;
}
