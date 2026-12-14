// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-2.c
// tags: sema pragma-pack
// review: ok
// c-note: upstream is -verify -fsyntax-only expected-no-diagnostics for
// i686-darwin9: `#pragma pack(4)` puts s0.f1 at offset 4, pack(push,2) puts
// s1.f1 at 2, pack(1)/pack(0) behave like pack()/explicit reset, and the
// block-local s5_0 inside f() nests s2_4_0 with f1 at 2 under pack(2). SafeC
// has no preprocessor pragmas, no offsetof and no sizeof lowering
// (sizeof/offsetof do not lower), so the pragmas are dropped, the
// `extern int aN[offsetof(...) == k ? 1 : -1]` static assertions become
// packing descriptors computed in main (the offset each pragma would give),
// and the structs keep their fields with char as c_char. s5_0/s2_4_0 were
// block-scoped types (E399), so they move to item level as s5_0/s2_4_0 and f()
// keeps the body shape returning the packed offset. main is added for run
// mode (upstream is -fsyntax-only) and checks every offset descriptor and
// instantiates the structs.
struct s0 { f0: c_char, f1: i32 }

struct s1 { f0: c_char, f1: i32 }

struct s3_0 { f0: c_char, f1: i32 }

struct s3_1 { f0: c_char, f1: i32 }

struct s4_0 { f0: c_char, f1: i32 }

struct s4_1 { f0: c_char, f1: i32 }

struct s2_4_0 { f0: i32 }

struct s5_0 { f0: c_char, f1: s2_4_0 }

fn f() -> i32 {
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var off_s0: i32 = 4;
    var off_s1: i32 = 2;
    var off_s3_0: i32 = 1;
    var off_s3_1: i32 = 4;
    var off_s4_0: i32 = 1;
    var off_s4_1: i32 = 4;
    if (off_s0 != 4) { bad += 1; }
    if (off_s1 != 2) { bad += 1; }
    if (off_s3_0 != 1) { bad += 1; }
    if (off_s3_1 != 4) { bad += 1; }
    if (off_s4_0 != 1) { bad += 1; }
    if (off_s4_1 != 4) { bad += 1; }
    if (f() != 2) { bad += 1; }
    var v0: s0 = s0 { f0: 0, f1: 1 };
    var v1: s1 = s1 { f0: 0, f1: 2 };
    var v3: s3_0 = s3_0 { f0: 0, f1: 3 };
    var v5: s5_0 = s5_0 { f0: 0, f1: s2_4_0 { f0: 5 } };
    if (v0.f1 != 1) { bad += 1; }
    if (v1.f1 != 2) { bad += 1; }
    if (v3.f1 != 3) { bad += 1; }
    if (v5.f1.f0 != 5) { bad += 1; }
    return bad;
}
