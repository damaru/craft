// source: refs/rust/src/llvm-project/clang/test/Sema/align-arm-apcs.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream. The C test asserts that on the ARM
// APCS ABI `struct s0` (a double followed by an int) has alignment 4 by
// declaring `char chk0[__alignof__(struct s0) == 4 ? 1 : -1]`. SafeC has no
// __alignof__, and the emitter cannot lower sizeof/alignof (E600-slice), so the
// alignment assertion cannot be expressed; the struct is kept and main is added
// because upstream is -fsyntax-only.
struct s0 { f0: f64, f1: i32 }

fn main() -> i32 {
    var s: s0 = s0 { f0: 0.0, f1: 0 };
    return s.f1;
}
