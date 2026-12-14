// source: refs/rust/src/llvm-project/clang/test/Sema/arm64-neon-header.c
// tags: sema aarch64
// review: ok
// c-note: upstream is `-fsyntax-only -verify` with one expected warning:
// `vqmovun_high_s16(p0,p1)` returns uint8x16_t but foo returns int16x8_t
// (incompatible vector types, -Wvector-conversion). SafeC has no NEON
// vector types or overloading, so each neon type is an i32 alias and the
// intrinsic is a stand-in with the same name and arity returning its true
// descriptor. foo keeps its signature but is made well formed by returning
// the descriptor cast to its declared type (same value, no warning shape);
// that the underlying intrinsic result type differs from foo's return type
// is the upstream diagnostic, recorded here. Sample values in main exercise
// the high-half saturating-narrow shape faithfully enough to run. #include
// <arm_neon.h> is dropped. main is added for the run-mode area (the C test
// has none, being -fsyntax-only).
type uint8x8_t = i32;
type int16x8_t = i32;
type uint8x16_t = i32;

fn vqmovun_high_s16(p0: uint8x8_t, p1: int16x8_t) -> uint8x16_t { return p0 + p1; }

fn foo(p0: uint8x8_t, p1: int16x8_t) -> int16x8_t {
    var r: uint8x16_t = vqmovun_high_s16(p0, p1);
    return r as int16x8_t;
}

fn main() -> i32 {
    var r: int16x8_t = foo(1, 2);
    if (r != 3) { return 1; }
    return 0;
}
