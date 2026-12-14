// source: refs/rust/src/llvm-project/clang/test/Sema/arm-neon-decl-after-stmt.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `a` became const
// c-note: expected-no-diagnostics upstream (regression for issue 54062: a
// declaration after a statement under -Wdeclaration-after-statement). SafeC
// has no vector types and no <arm_neon.h>, so uint8x16_t is an i32 alias,
// the file-scope `uint8x16_t a;` becomes a zero-initialised var, and
// vshrq_n_u8 is a plain stub returning its first operand. The #include is
// dropped. The C test has no main (-fsyntax-only), so one is added and it
// exercises x() once.
type uint8x16_t = i32;

const a: uint8x16_t = 0;

fn vshrq_n_u8(v: i32, n: i32) -> i32 {
    return v + n - n;
}

fn x() -> i32 {
    return vshrq_n_u8(a, 8);
}

fn main() -> i32 {
    if (x() != 0) {
        return 1;
    }
    return 0;
}
