// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-align-packed.c
// tags: sema pragma
// review: ok
// c-note: upstream is expected-no-diagnostics: it checks five layout
// assertions as `extern int a[sizeof(...) == N ? 1 : -1]` tricks -- s0 under
// `#pragma pack(push,1)` (char+int aligned(4), size 5), s1 as
// `__attribute__((packed))` (same fields, size 8 because the aligned(4)
// attribute overrides pack), s2 under `#pragma options align=packed` (size
// 5), s3_0 under `#pragma pack(1)` (uchar+uint, size 5) and s3_1 after
// `align=reset` (size 8). SafeC has no pragmas, no packed/aligned attributes,
// and no sizeof that lowers, so the well-formed ok_ file keeps every
// struct's name and field order with concrete fields (char->i32, int->i32,
// unsigned char->i32, unsigned int->c_uint via a typed local), drops all
// pragmas/attributes and array-size assertions, and main builds one instance
// of each and checks the fields are 0 (the upstream sizes 5/8/5/5/8 are
// recorded here, not asserted). The c_uint field is initialised from a typed
// local because literal casts like `0 as c_uint` are E314. main is added for
// run mode (C has none).
struct s0 { f0: i32, f1: i32 }
struct s1 { f0: i32, f1: i32 }
struct s2 { f0: i32, f1: i32 }
struct s3_0 { f0: i32, f1: c_uint }
struct s3_1 { f0: i32, f1: c_uint }
fn main() -> i32 {
    var a0: s0 = s0 { f0: 0, f1: 0 };
    var a1: s1 = s1 { f0: 0, f1: 0 };
    var a2: s2 = s2 { f0: 0, f1: 0 };
    var zu: c_uint = 0;
    var a3: s3_0 = s3_0 { f0: 0, f1: zu };
    var a4: s3_1 = s3_1 { f0: 0, f1: zu };
    var bad: i32 = 0;
    bad += a0.f0 + a0.f1 + a1.f0 + a1.f1 + a2.f0 + a2.f1 + a3.f0 + a4.f0;
    if (a3.f1 != zu) { bad += 1; }
    if (a4.f1 != zu) { bad += 1; }
    return bad;
}
