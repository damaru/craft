// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-align-mac68k.c
// tags: sema pragma
// review: ok
// c-note: upstream is expected-no-diagnostics: under `#pragma options
// align=mac68k` (2-byte alignment) it checks 26 layout assertions
// (offsetof/sizeof/__alignof of s1..s11 plus vector types v2f_t/v4f_t, and
// block-scoped s12) encoded as `extern int aN_M[cond ? 1 : -1]` array-size
// tricks; s5/s6/s7/s8/s9 use bit-fields, s3/s11 use vector fields, s9 uses a
// char[3] field. SafeC has no pragmas, no sizeof/alignof/offsetof that
// lower, no __attribute__((vector_size)), no bit-fields, and block-scoped
// type E399, so the well-formed ok_ file keeps every struct's name and field
// order with concrete i32/f32 fields (char->i32, double->f64, v2f_t/v4f_t
// fields->i32, unsigned bit-fields->i32 fields, zero-width fields dropped,
// char[3] field flattened to lane fields f0/f0_1/f0_2), keeps s12 at item
// level, drops all array-size assertions and the pragma, and main builds one
// instance of each struct and checks the named fields are 0 (the upstream
// layout numbers -- s1: off 0/2 size 6 align 2, s2: 0/2/10/2, s3: 0/2/18/2,
// s4: 0/1/2/2, s5: size 4/align 2, s6: 0/2, s7: 2/2, s8: 2/2, s9: 6/2,
// s10: 2/2, s11: 0/2/10/2, s12: size 6 -- are recorded here, not asserted).
// main is added for run mode (C has none; f12 becomes a plain fn called by main).
struct s1 { f0: i32, f1: i32 }
struct s2 { f0: i32, f1: f64 }
struct s3 { f0: i32, f1: i32 }
struct s4 { f0: i32, f1: i32 }
struct s5 { f0: i32, f1: i32 }
struct s6 { f0: i32 }
struct s7 { f0: i32 }
struct s8 { f0: i32, f1: i32 }
struct s9 { f0: i32, f0_1: i32, f0_2: i32, f1: i32 }
struct s10 { f0: i32 }
struct s11 { f0: i32, f1: i32 }
struct s12 { f0: i32, f1: i32 }
fn f12() -> i32 {
    var v: s12 = s12 { f0: 0, f1: 0 };
    return v.f0 + v.f1;
}
fn main() -> i32 {
    var a1: s1 = s1 { f0: 0, f1: 0 };
    var a2: s2 = s2 { f0: 0, f1: 0.0 };
    var a3: s3 = s3 { f0: 0, f1: 0 };
    var a4: s4 = s4 { f0: 0, f1: 0 };
    var a5: s5 = s5 { f0: 0, f1: 0 };
    var a6: s6 = s6 { f0: 0 };
    var a7: s7 = s7 { f0: 0 };
    var a8: s8 = s8 { f0: 0, f1: 0 };
    var a9: s9 = s9 { f0: 0, f0_1: 0, f0_2: 0, f1: 0 };
    var a10: s10 = s10 { f0: 0 };
    var a11: s11 = s11 { f0: 0, f1: 0 };
    var bad: i32 = 0;
    bad += a1.f0 + a1.f1 + a3.f0 + a3.f1 + a4.f0 + a4.f1 + a5.f0 + a5.f1;
    bad += a6.f0 + a7.f0 + a8.f0 + a8.f1 + a9.f0 + a9.f0_1 + a9.f0_2 + a9.f1;
    bad += a10.f0 + a11.f0 + a11.f1 + f12();
    if (a2.f1 != 0.0) { bad += 1; }
    return bad;
}
