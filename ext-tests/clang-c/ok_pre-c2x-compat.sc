// source: refs/rust/src/llvm-project/clang/test/Sema/pre-c2x-compat.c
// tags: sema c23
// review: fixed E401/ISS-173 migration: read-only globals digit_seps,u8_char became const
// c-note: upstream only checks two -Wpre-c2x-compat warnings under -std=c2x:
// a digit separator in `123'456` and the `u8'x'` unicode literal. SafeC has no
// digit separators and no u8 char literals, so `digit_seps` drops the separator
// (123456, same value) and `u8_char` keeps the character value 120 ('x') in a
// c_uchar. The values are verified in main, added since the C had none.
const digit_seps: i32 = 123456;

const u8_char: c_uchar = 120;

fn main() -> i32 {
    if (digit_seps != 123456) { return 1; }
    if ((u8_char as i32) != 120) { return 2; }
    return 0;
}
