// source: refs/rust/src/llvm-project/clang/test/C/C23/n3030_1.c
// tags: c23 cf
// review: ok
// c-note: upstream is -ast-dump/FileCheck for C23 enum underlying types: `enum const_enum : const short`, `enum atomic_enum1 : _Atomic(int)` and `enum atomic_enum2 : _Atomic long long`, checking the dumped underlying type is the unqualified, non-atomic type (short/int/long long). SafeC enums have no underlying-type syntax and no _Atomic, so the three enums keep their shape as plain implicit-discriminant enums and the qualifiers are recorded here; the FileCheck expectations become value checks in main. main is added (C test has none, it is an AST-dump probe) and checks the enumerators are 0.
enum const_enum3030 { ConstE }
enum atomic_enum1_3030 { AtomicE1 }
enum atomic_enum2_3030 { AtomicE2 }

fn main() -> i32 {
    var bad: i32 = 0;
    if ((const_enum3030.ConstE as i32) != 0) { bad += 1; }
    if ((atomic_enum1_3030.AtomicE1 as i32) != 0) { bad += 1; }
    if ((atomic_enum2_3030.AtomicE2 as i32) != 0) { bad += 1; }
    var a: c_short = 0;
    var b: i32 = 0;
    var c: c_longlong = 0;
    if (a != 0) { bad += 1; }
    if (b != 0) { bad += 1; }
    if (c != 0) { bad += 1; }
    return bad;
}
