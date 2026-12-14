// source: refs/rust/src/llvm-project/clang/test/Sema/ms_bitfield_layout.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream dumps MS bit-field record layout (FileCheck) for
// structs/unions A-I and their pack(1) twins A1-I1, then sizes
// int x[sizeof(A)+...+sizeof(I1)]. SafeC has no bit-fields, no
// #pragma pack and no __declspec(align), so every bit-field becomes a
// plain field of its declared type with the width dropped (char ->
// c_char, short -> c_short, int -> i32, long long -> c_longlong,
// unsigned short/char/long -> c_ushort/c_uchar/c_ulong), anonymous
// zero-width fields (int:0 etc.) are omitted except in I/I1 whose only
// members are anonymous — there a single named pad field stands for
// them, since empty structs fail to lower — E/G/E1/G1 unions keep
// union form with plain fields, and the pack(1) block is dropped (A1-I1
// repeat A-I). The sizeof-sum array trick is dropped because sizeof
// does not lower (E600-slice); the C sizes (16,6,8,2,8,16,4,4,2 and
// the packed 12,4,4,2,8,15,4,8,2) live only in this note. main added
// for run mode (the C test has none), instantiates one value of the
// first struct and returns 0.
struct A { x: c_char, a: i32, c: i32, b: c_char, d: c_char, y: c_short }
struct B { x: c_char, a: c_short, y: c_char }
struct C { x: c_char, a: c_short, y: c_char }
struct D { x: c_char, y: c_char }
union E { x: c_char, a: c_longlong, b: i32, y: c_short }
struct F { x: c_char, a: c_char, b: c_char, c: c_char, d: c_short, e: c_short, f: c_short, g: c_short, h: c_short, i: c_short, y: c_short }
union G { x: c_char, a: i32, y: c_short }
struct H { a: c_ushort, c: c_ushort }
struct I { pad: c_short }
struct A1 { x: c_char, a: i32, c: i32, b: c_char, d: c_char, y: c_short }
struct B1 { x: c_char, a: c_short, y: c_char }
struct C1 { x: c_char, a: c_short, y: c_char }
struct D1 { x: c_char, y: c_char }
union E1 { x: c_char, a: c_longlong, b: i32, y: c_short }
struct F1 { x: c_char, a: c_char, b: c_char, c: c_char, d: c_short, e: c_short, f: c_short, g: c_short, h: c_short, i: c_short, y: c_short }
union G1 { x: c_char, a: i32, y: c_short }
struct H1 { a: c_ulong, c: c_ulong }
struct I1 { pad: c_short }

fn main() -> i32 {
    var v: A = A { x: 0, a: 0, c: 0, b: 0, d: 0, y: 0 };
    var w: I = I { pad: 0 };
    if (v.a != 0) { return 1; }
    if (w.pad != 0) { return 2; }
    return 0;
}
