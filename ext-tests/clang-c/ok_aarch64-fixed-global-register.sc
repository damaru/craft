// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fixed-global-register.c
// tags: sema aarch64
// review: fixed E401 migration: 10 read-only globals `w0`, `x0`, `i1`, ... (+7 more) became const
// c-note: upstream checks global register variables bound to asm registers,
// with errors for a size mismatch and for reserved registers. SafeC has no
// register variables and no asm register binding, so each declaration is an
// ordinary global var of the matching type (char -> c_char, long long ->
// c_longlong, int -> i32, long -> c_long), and wN is the 32-bit half of xN so
// the pairs share one value. The reserved-register errors have no counterpart.
// main is added for the run-mode area.
const w0: i32 = 0;
const x0: c_long = 0;
const i1: c_char = 0;
const l2: c_longlong = 0;
const w3: i32 = 0;
const x3: c_long = 0;
const w4: i32 = 0;
const x4: c_long = 0;
const w18: i32 = 0;
const x18: c_long = 0;

fn main() -> i32 {
    return w0 + (x0 as i32) + (i1 as i32) + (l2 as i32) + w3 + (x3 as i32) + w4
        + (x4 as i32) + w18 + (x18 as i32);
}
