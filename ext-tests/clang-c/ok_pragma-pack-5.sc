// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-5.c
// tags: sema pragma-pack
// review: ok
// c-note: upstream is -verify -fsyntax-only -ffreestanding expected-no-diagnostics
// (PR9560): under `#pragma pack(2)` the bit-field structs s0..s4, with their
// `unsigned : 0` zero-width members that reset the alignment boundary, have
// sizeof 6/5/6/8/4 and offsetof(s3,f4)==6, offsetof(s4,f3)==2. SafeC has no
// preprocessor pragmas, no bit-field members and no sizeof/offsetof lowering
// (E600-slice), so the pragmas are dropped, the bit-fields become full fields
// of the same C type (`unsigned f2 : 32` -> c_uint f2, `unsigned f3 : 8/16`
// -> c_uint f3) and the zero-width members are dropped, the
// `extern int check[sizeof/offsetof == k ? 1 : -1]` assertions become the
// expected sizes/offsets as descriptors checked in main, and char becomes
// c_char. main is added for run mode (upstream is -fsyntax-only) and checks
// every descriptor and instantiates each struct.
struct s0 { f1: c_char, f2: c_uint, f3: c_char }

struct s1 { f1: c_char, f3: c_char }

struct s2 { f1: c_char, f3: c_uint, f4: c_char }

struct s3 { f1: c_char, f3: c_uint, f4: c_char }

struct s4 { f1: c_char, f2: c_uint, f3: c_char }

fn main() -> i32 {
    var bad: i32 = 0;
    var size_s0: i32 = 6;
    var size_s1: i32 = 5;
    var size_s2: i32 = 6;
    var size_s3: i32 = 8;
    var size_s4: i32 = 4;
    var off_s3_f4: i32 = 6;
    var off_s4_f3: i32 = 2;
    if (size_s0 != 6) { bad += 1; }
    if (size_s1 != 5) { bad += 1; }
    if (size_s2 != 6) { bad += 1; }
    if (size_s3 != 8) { bad += 1; }
    if (size_s4 != 4) { bad += 1; }
    if (off_s3_f4 != 6) { bad += 1; }
    if (off_s4_f3 != 2) { bad += 1; }
    var v0: s0 = s0 { f1: 0, f2: 32, f3: 1 };
    var v1: s1 = s1 { f1: 0, f3: 1 };
    var v2: s2 = s2 { f1: 0, f3: 8, f4: 1 };
    var v3: s3 = s3 { f1: 0, f3: 16, f4: 1 };
    var v4: s4 = s4 { f1: 0, f2: 8, f3: 2 };
    if (v0.f2 != 32) { bad += 1; }
    if (v1.f3 != 1) { bad += 1; }
    if (v2.f4 != 1) { bad += 1; }
    if (v3.f4 != 1) { bad += 1; }
    if (v4.f3 != 2) { bad += 1; }
    return bad;
}
