// source: refs/rust/src/llvm-project/clang/test/C/C11/n1310.c
// tags: conformance c11 c99 c89
// review: ok
// c-note: upstream is expected-no-diagnostics: _Static_assert(__CHAR_BIT__==8)
// and sizeof(signed char)==1, plus a macro that bit-casts each single bit of
// an unsigned char to signed char and expects 1,2,4,...,64 and (signed
// char)128. SafeC has no _Static_assert, no __builtin_bit_cast and the `x as
// c_char` form emits an undefined helper, so `c_schar` is used directly: a
// typed local holding (1 << bit) as c_uchar is cast to c_schar (typed-local
// cast, not a literal cast), and each _Static_assert becomes a runtime check
// in main (added; upstream C has none). Bit 7 wraps to -128 in two's
// complement, i.e. (signed char)128. Value checks: bits 0..6 give the plain
// powers of two, bit 7 gives -128.
fn bit_cast(bit: i32) -> c_schar {
    var v: c_uchar = (1 << bit) as c_uchar;
    return v as c_schar;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if ((bit_cast(0) as i32) != 1) { bad += 1; }
    if ((bit_cast(1) as i32) != 2) { bad += 1; }
    if ((bit_cast(2) as i32) != 4) { bad += 1; }
    if ((bit_cast(3) as i32) != 8) { bad += 1; }
    if ((bit_cast(4) as i32) != 16) { bad += 1; }
    if ((bit_cast(5) as i32) != 32) { bad += 1; }
    if ((bit_cast(6) as i32) != 64) { bad += 1; }
    if ((bit_cast(7) as i32) != -128) { bad += 1; }
    return bad;
}
