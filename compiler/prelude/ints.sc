// SafeC prelude, unit 4 of 9: the integer types (language §13.1, §13.2, Q179)
// and their equalities and orders (generics.md §4, Q140).
//
// GENERATED FILE - do not edit.  It is written by tools/gen_ints.sh and
// committed; tools/check_prelude.sh regenerates it and diffs:
//
//     sh tools/gen_ints.sh | diff - prelude/ints.sc
//
// T is the receiver's type, U the unsigned type of the same width, and every
// shift amount is a u32.  The methods never allocate and are pure; they are
// total except where spec/lib/num.md §6.1 states a trap (a zero divisor for
// the saturating and wrapping forms, `abs` and `pow` on overflow, `isqrt` of a
// negative value, and the shift rules).  `min_value()` and `max_value()` are
// folded by the compiler into constants (language §3.2).
//
// `abs`, `checked_abs`, `wrapping_abs` and `unsigned_abs` exist for the signed
// types only and `gcd` for the unsigned types only (num.md §6.1, Q183); c_char
// takes both families because its signedness is the target's (§13.2, and this
// file is static).  char is not an integer type and takes no method; bool
// takes none either (Q179, §4.1).  Both take the comparison satisfactions at
// the end of the file.
//
// Eq and Ord for these types state laws, so they are in prelude/laws.sc
// (rules.md B.9); laws.sc binds the same T_equals, T_lt and T_le functions.

// ---- the Q179 method table (BLOCKED, see TABLE in tools/gen_ints.sh) ----
//
// BLOCKED(M2-methods): the M2 resolver reports E201 when one method name is
// declared for two types, so this table cannot load yet; language §13.1 (Q179)
// and Q181 require it, and it is the whole point of this unit.  The canonical
// text follows, commented: set TABLE=live in tools/gen_ints.sh and regenerate
// once a method name may be declared for more than one type.  Nothing else in
// this file or in the generator changes with it.

// ---- i8 ----

// pub fn i8.checked_add(self: i8, b: i8) -> Option(i8);
// pub fn i8.checked_sub(self: i8, b: i8) -> Option(i8);
// pub fn i8.checked_mul(self: i8, b: i8) -> Option(i8);
// pub fn i8.checked_div(self: i8, b: i8) -> Option(i8);
// pub fn i8.checked_rem(self: i8, b: i8) -> Option(i8);
// pub fn i8.checked_neg(self: i8) -> Option(i8);
// pub fn i8.checked_shl(self: i8, n: u32) -> Option(i8);
// pub fn i8.checked_shr(self: i8, n: u32) -> Option(i8);
// pub fn i8.saturating_add(self: i8, b: i8) -> i8;
// pub fn i8.saturating_sub(self: i8, b: i8) -> i8;
// pub fn i8.saturating_mul(self: i8, b: i8) -> i8;
// pub fn i8.saturating_div(self: i8, b: i8) -> i8;
// pub fn i8.saturating_rem(self: i8, b: i8) -> i8;
// pub fn i8.saturating_neg(self: i8) -> i8;
// pub fn i8.saturating_shl(self: i8, n: u32) -> i8;
// pub fn i8.saturating_shr(self: i8, n: u32) -> i8;
// pub fn i8.wrapping_add(self: i8, b: i8) -> i8;
// pub fn i8.wrapping_sub(self: i8, b: i8) -> i8;
// pub fn i8.wrapping_mul(self: i8, b: i8) -> i8;
// pub fn i8.wrapping_div(self: i8, b: i8) -> i8;
// pub fn i8.wrapping_rem(self: i8, b: i8) -> i8;
// pub fn i8.wrapping_neg(self: i8) -> i8;
// pub fn i8.wrapping_shl(self: i8, n: u32) -> i8;
// pub fn i8.wrapping_shr(self: i8, n: u32) -> i8;
// pub fn i8.abs(self: i8) -> i8;
// pub fn i8.checked_abs(self: i8) -> Option(i8);
// pub fn i8.wrapping_abs(self: i8) -> i8;
// pub fn i8.unsigned_abs(self: i8) -> u8;
// pub fn i8.abs_diff(self: i8, b: i8) -> u8;
// pub fn i8.isqrt(self: i8) -> i8;
// pub fn i8.pow(self: i8, e: u32) -> i8;
// pub fn i8.checked_pow(self: i8, e: u32) -> Option(i8);
// pub fn i8.count_ones(self: i8) -> u32;
// pub fn i8.leading_zeros(self: i8) -> u32;
// pub fn i8.trailing_zeros(self: i8) -> u32;
// pub fn i8.rotate_left(self: i8, n: u32) -> i8;
// pub fn i8.rotate_right(self: i8, n: u32) -> i8;
// pub fn i8.swap_bytes(self: i8) -> i8;
// pub fn i8.to_le(self: i8) -> i8;
// pub fn i8.to_be(self: i8) -> i8;
// pub fn i8.from_le(x: i8) -> i8;
// pub fn i8.from_be(x: i8) -> i8;
// pub fn i8.min_value() -> i8;
// pub fn i8.max_value() -> i8;
// pub fn i8.checked_from(I: type, x: I) -> Option(i8) where Integer(I);

// ---- i16 ----

// pub fn i16.checked_add(self: i16, b: i16) -> Option(i16);
// pub fn i16.checked_sub(self: i16, b: i16) -> Option(i16);
// pub fn i16.checked_mul(self: i16, b: i16) -> Option(i16);
// pub fn i16.checked_div(self: i16, b: i16) -> Option(i16);
// pub fn i16.checked_rem(self: i16, b: i16) -> Option(i16);
// pub fn i16.checked_neg(self: i16) -> Option(i16);
// pub fn i16.checked_shl(self: i16, n: u32) -> Option(i16);
// pub fn i16.checked_shr(self: i16, n: u32) -> Option(i16);
// pub fn i16.saturating_add(self: i16, b: i16) -> i16;
// pub fn i16.saturating_sub(self: i16, b: i16) -> i16;
// pub fn i16.saturating_mul(self: i16, b: i16) -> i16;
// pub fn i16.saturating_div(self: i16, b: i16) -> i16;
// pub fn i16.saturating_rem(self: i16, b: i16) -> i16;
// pub fn i16.saturating_neg(self: i16) -> i16;
// pub fn i16.saturating_shl(self: i16, n: u32) -> i16;
// pub fn i16.saturating_shr(self: i16, n: u32) -> i16;
// pub fn i16.wrapping_add(self: i16, b: i16) -> i16;
// pub fn i16.wrapping_sub(self: i16, b: i16) -> i16;
// pub fn i16.wrapping_mul(self: i16, b: i16) -> i16;
// pub fn i16.wrapping_div(self: i16, b: i16) -> i16;
// pub fn i16.wrapping_rem(self: i16, b: i16) -> i16;
// pub fn i16.wrapping_neg(self: i16) -> i16;
// pub fn i16.wrapping_shl(self: i16, n: u32) -> i16;
// pub fn i16.wrapping_shr(self: i16, n: u32) -> i16;
// pub fn i16.abs(self: i16) -> i16;
// pub fn i16.checked_abs(self: i16) -> Option(i16);
// pub fn i16.wrapping_abs(self: i16) -> i16;
// pub fn i16.unsigned_abs(self: i16) -> u16;
// pub fn i16.abs_diff(self: i16, b: i16) -> u16;
// pub fn i16.isqrt(self: i16) -> i16;
// pub fn i16.pow(self: i16, e: u32) -> i16;
// pub fn i16.checked_pow(self: i16, e: u32) -> Option(i16);
// pub fn i16.count_ones(self: i16) -> u32;
// pub fn i16.leading_zeros(self: i16) -> u32;
// pub fn i16.trailing_zeros(self: i16) -> u32;
// pub fn i16.rotate_left(self: i16, n: u32) -> i16;
// pub fn i16.rotate_right(self: i16, n: u32) -> i16;
// pub fn i16.swap_bytes(self: i16) -> i16;
// pub fn i16.to_le(self: i16) -> i16;
// pub fn i16.to_be(self: i16) -> i16;
// pub fn i16.from_le(x: i16) -> i16;
// pub fn i16.from_be(x: i16) -> i16;
// pub fn i16.min_value() -> i16;
// pub fn i16.max_value() -> i16;
// pub fn i16.checked_from(I: type, x: I) -> Option(i16) where Integer(I);

// ---- i32 ----

// pub fn i32.checked_add(self: i32, b: i32) -> Option(i32);
// pub fn i32.checked_sub(self: i32, b: i32) -> Option(i32);
// pub fn i32.checked_mul(self: i32, b: i32) -> Option(i32);
// pub fn i32.checked_div(self: i32, b: i32) -> Option(i32);
// pub fn i32.checked_rem(self: i32, b: i32) -> Option(i32);
// pub fn i32.checked_neg(self: i32) -> Option(i32);
// pub fn i32.checked_shl(self: i32, n: u32) -> Option(i32);
// pub fn i32.checked_shr(self: i32, n: u32) -> Option(i32);
// pub fn i32.saturating_add(self: i32, b: i32) -> i32;
// pub fn i32.saturating_sub(self: i32, b: i32) -> i32;
// pub fn i32.saturating_mul(self: i32, b: i32) -> i32;
// pub fn i32.saturating_div(self: i32, b: i32) -> i32;
// pub fn i32.saturating_rem(self: i32, b: i32) -> i32;
// pub fn i32.saturating_neg(self: i32) -> i32;
// pub fn i32.saturating_shl(self: i32, n: u32) -> i32;
// pub fn i32.saturating_shr(self: i32, n: u32) -> i32;
// pub fn i32.wrapping_add(self: i32, b: i32) -> i32;
// pub fn i32.wrapping_sub(self: i32, b: i32) -> i32;
// pub fn i32.wrapping_mul(self: i32, b: i32) -> i32;
// pub fn i32.wrapping_div(self: i32, b: i32) -> i32;
// pub fn i32.wrapping_rem(self: i32, b: i32) -> i32;
// pub fn i32.wrapping_neg(self: i32) -> i32;
// pub fn i32.wrapping_shl(self: i32, n: u32) -> i32;
// pub fn i32.wrapping_shr(self: i32, n: u32) -> i32;
// pub fn i32.abs(self: i32) -> i32;
// pub fn i32.checked_abs(self: i32) -> Option(i32);
// pub fn i32.wrapping_abs(self: i32) -> i32;
// pub fn i32.unsigned_abs(self: i32) -> u32;
// pub fn i32.abs_diff(self: i32, b: i32) -> u32;
// pub fn i32.isqrt(self: i32) -> i32;
// pub fn i32.pow(self: i32, e: u32) -> i32;
// pub fn i32.checked_pow(self: i32, e: u32) -> Option(i32);
// pub fn i32.count_ones(self: i32) -> u32;
// pub fn i32.leading_zeros(self: i32) -> u32;
// pub fn i32.trailing_zeros(self: i32) -> u32;
// pub fn i32.rotate_left(self: i32, n: u32) -> i32;
// pub fn i32.rotate_right(self: i32, n: u32) -> i32;
// pub fn i32.swap_bytes(self: i32) -> i32;
// pub fn i32.to_le(self: i32) -> i32;
// pub fn i32.to_be(self: i32) -> i32;
// pub fn i32.from_le(x: i32) -> i32;
// pub fn i32.from_be(x: i32) -> i32;
// pub fn i32.min_value() -> i32;
// pub fn i32.max_value() -> i32;
// pub fn i32.checked_from(I: type, x: I) -> Option(i32) where Integer(I);

// ---- i64 ----

// pub fn i64.checked_add(self: i64, b: i64) -> Option(i64);
// pub fn i64.checked_sub(self: i64, b: i64) -> Option(i64);
// pub fn i64.checked_mul(self: i64, b: i64) -> Option(i64);
// pub fn i64.checked_div(self: i64, b: i64) -> Option(i64);
// pub fn i64.checked_rem(self: i64, b: i64) -> Option(i64);
// pub fn i64.checked_neg(self: i64) -> Option(i64);
// pub fn i64.checked_shl(self: i64, n: u32) -> Option(i64);
// pub fn i64.checked_shr(self: i64, n: u32) -> Option(i64);
// pub fn i64.saturating_add(self: i64, b: i64) -> i64;
// pub fn i64.saturating_sub(self: i64, b: i64) -> i64;
// pub fn i64.saturating_mul(self: i64, b: i64) -> i64;
// pub fn i64.saturating_div(self: i64, b: i64) -> i64;
// pub fn i64.saturating_rem(self: i64, b: i64) -> i64;
// pub fn i64.saturating_neg(self: i64) -> i64;
// pub fn i64.saturating_shl(self: i64, n: u32) -> i64;
// pub fn i64.saturating_shr(self: i64, n: u32) -> i64;
// pub fn i64.wrapping_add(self: i64, b: i64) -> i64;
// pub fn i64.wrapping_sub(self: i64, b: i64) -> i64;
// pub fn i64.wrapping_mul(self: i64, b: i64) -> i64;
// pub fn i64.wrapping_div(self: i64, b: i64) -> i64;
// pub fn i64.wrapping_rem(self: i64, b: i64) -> i64;
// pub fn i64.wrapping_neg(self: i64) -> i64;
// pub fn i64.wrapping_shl(self: i64, n: u32) -> i64;
// pub fn i64.wrapping_shr(self: i64, n: u32) -> i64;
// pub fn i64.abs(self: i64) -> i64;
// pub fn i64.checked_abs(self: i64) -> Option(i64);
// pub fn i64.wrapping_abs(self: i64) -> i64;
// pub fn i64.unsigned_abs(self: i64) -> u64;
// pub fn i64.abs_diff(self: i64, b: i64) -> u64;
// pub fn i64.isqrt(self: i64) -> i64;
// pub fn i64.pow(self: i64, e: u32) -> i64;
// pub fn i64.checked_pow(self: i64, e: u32) -> Option(i64);
// pub fn i64.count_ones(self: i64) -> u32;
// pub fn i64.leading_zeros(self: i64) -> u32;
// pub fn i64.trailing_zeros(self: i64) -> u32;
// pub fn i64.rotate_left(self: i64, n: u32) -> i64;
// pub fn i64.rotate_right(self: i64, n: u32) -> i64;
// pub fn i64.swap_bytes(self: i64) -> i64;
// pub fn i64.to_le(self: i64) -> i64;
// pub fn i64.to_be(self: i64) -> i64;
// pub fn i64.from_le(x: i64) -> i64;
// pub fn i64.from_be(x: i64) -> i64;
// pub fn i64.min_value() -> i64;
// pub fn i64.max_value() -> i64;
// pub fn i64.checked_from(I: type, x: I) -> Option(i64) where Integer(I);

// ---- isize ----

// pub fn isize.checked_add(self: isize, b: isize) -> Option(isize);
// pub fn isize.checked_sub(self: isize, b: isize) -> Option(isize);
// pub fn isize.checked_mul(self: isize, b: isize) -> Option(isize);
// pub fn isize.checked_div(self: isize, b: isize) -> Option(isize);
// pub fn isize.checked_rem(self: isize, b: isize) -> Option(isize);
// pub fn isize.checked_neg(self: isize) -> Option(isize);
// pub fn isize.checked_shl(self: isize, n: u32) -> Option(isize);
// pub fn isize.checked_shr(self: isize, n: u32) -> Option(isize);
// pub fn isize.saturating_add(self: isize, b: isize) -> isize;
// pub fn isize.saturating_sub(self: isize, b: isize) -> isize;
// pub fn isize.saturating_mul(self: isize, b: isize) -> isize;
// pub fn isize.saturating_div(self: isize, b: isize) -> isize;
// pub fn isize.saturating_rem(self: isize, b: isize) -> isize;
// pub fn isize.saturating_neg(self: isize) -> isize;
// pub fn isize.saturating_shl(self: isize, n: u32) -> isize;
// pub fn isize.saturating_shr(self: isize, n: u32) -> isize;
// pub fn isize.wrapping_add(self: isize, b: isize) -> isize;
// pub fn isize.wrapping_sub(self: isize, b: isize) -> isize;
// pub fn isize.wrapping_mul(self: isize, b: isize) -> isize;
// pub fn isize.wrapping_div(self: isize, b: isize) -> isize;
// pub fn isize.wrapping_rem(self: isize, b: isize) -> isize;
// pub fn isize.wrapping_neg(self: isize) -> isize;
// pub fn isize.wrapping_shl(self: isize, n: u32) -> isize;
// pub fn isize.wrapping_shr(self: isize, n: u32) -> isize;
// pub fn isize.abs(self: isize) -> isize;
// pub fn isize.checked_abs(self: isize) -> Option(isize);
// pub fn isize.wrapping_abs(self: isize) -> isize;
// pub fn isize.unsigned_abs(self: isize) -> usize;
// pub fn isize.abs_diff(self: isize, b: isize) -> usize;
// pub fn isize.isqrt(self: isize) -> isize;
// pub fn isize.pow(self: isize, e: u32) -> isize;
// pub fn isize.checked_pow(self: isize, e: u32) -> Option(isize);
// pub fn isize.count_ones(self: isize) -> u32;
// pub fn isize.leading_zeros(self: isize) -> u32;
// pub fn isize.trailing_zeros(self: isize) -> u32;
// pub fn isize.rotate_left(self: isize, n: u32) -> isize;
// pub fn isize.rotate_right(self: isize, n: u32) -> isize;
// pub fn isize.swap_bytes(self: isize) -> isize;
// pub fn isize.to_le(self: isize) -> isize;
// pub fn isize.to_be(self: isize) -> isize;
// pub fn isize.from_le(x: isize) -> isize;
// pub fn isize.from_be(x: isize) -> isize;
// pub fn isize.min_value() -> isize;
// pub fn isize.max_value() -> isize;
// pub fn isize.checked_from(I: type, x: I) -> Option(isize) where Integer(I);

// ---- u8 ----

// pub fn u8.checked_add(self: u8, b: u8) -> Option(u8);
// pub fn u8.checked_sub(self: u8, b: u8) -> Option(u8);
// pub fn u8.checked_mul(self: u8, b: u8) -> Option(u8);
// pub fn u8.checked_div(self: u8, b: u8) -> Option(u8);
// pub fn u8.checked_rem(self: u8, b: u8) -> Option(u8);
// pub fn u8.checked_neg(self: u8) -> Option(u8);
// pub fn u8.checked_shl(self: u8, n: u32) -> Option(u8);
// pub fn u8.checked_shr(self: u8, n: u32) -> Option(u8);
// pub fn u8.saturating_add(self: u8, b: u8) -> u8;
// pub fn u8.saturating_sub(self: u8, b: u8) -> u8;
// pub fn u8.saturating_mul(self: u8, b: u8) -> u8;
// pub fn u8.saturating_div(self: u8, b: u8) -> u8;
// pub fn u8.saturating_rem(self: u8, b: u8) -> u8;
// pub fn u8.saturating_neg(self: u8) -> u8;
// pub fn u8.saturating_shl(self: u8, n: u32) -> u8;
// pub fn u8.saturating_shr(self: u8, n: u32) -> u8;
// pub fn u8.wrapping_add(self: u8, b: u8) -> u8;
// pub fn u8.wrapping_sub(self: u8, b: u8) -> u8;
// pub fn u8.wrapping_mul(self: u8, b: u8) -> u8;
// pub fn u8.wrapping_div(self: u8, b: u8) -> u8;
// pub fn u8.wrapping_rem(self: u8, b: u8) -> u8;
// pub fn u8.wrapping_neg(self: u8) -> u8;
// pub fn u8.wrapping_shl(self: u8, n: u32) -> u8;
// pub fn u8.wrapping_shr(self: u8, n: u32) -> u8;
// pub fn u8.abs_diff(self: u8, b: u8) -> u8;
// pub fn u8.isqrt(self: u8) -> u8;
// pub fn u8.pow(self: u8, e: u32) -> u8;
// pub fn u8.checked_pow(self: u8, e: u32) -> Option(u8);
// pub fn u8.gcd(self: u8, b: u8) -> u8;
// pub fn u8.count_ones(self: u8) -> u32;
// pub fn u8.leading_zeros(self: u8) -> u32;
// pub fn u8.trailing_zeros(self: u8) -> u32;
// pub fn u8.rotate_left(self: u8, n: u32) -> u8;
// pub fn u8.rotate_right(self: u8, n: u32) -> u8;
// pub fn u8.swap_bytes(self: u8) -> u8;
// pub fn u8.to_le(self: u8) -> u8;
// pub fn u8.to_be(self: u8) -> u8;
// pub fn u8.from_le(x: u8) -> u8;
// pub fn u8.from_be(x: u8) -> u8;
// pub fn u8.min_value() -> u8;
// pub fn u8.max_value() -> u8;
// pub fn u8.checked_from(I: type, x: I) -> Option(u8) where Integer(I);

// ---- u16 ----

// pub fn u16.checked_add(self: u16, b: u16) -> Option(u16);
// pub fn u16.checked_sub(self: u16, b: u16) -> Option(u16);
// pub fn u16.checked_mul(self: u16, b: u16) -> Option(u16);
// pub fn u16.checked_div(self: u16, b: u16) -> Option(u16);
// pub fn u16.checked_rem(self: u16, b: u16) -> Option(u16);
// pub fn u16.checked_neg(self: u16) -> Option(u16);
// pub fn u16.checked_shl(self: u16, n: u32) -> Option(u16);
// pub fn u16.checked_shr(self: u16, n: u32) -> Option(u16);
// pub fn u16.saturating_add(self: u16, b: u16) -> u16;
// pub fn u16.saturating_sub(self: u16, b: u16) -> u16;
// pub fn u16.saturating_mul(self: u16, b: u16) -> u16;
// pub fn u16.saturating_div(self: u16, b: u16) -> u16;
// pub fn u16.saturating_rem(self: u16, b: u16) -> u16;
// pub fn u16.saturating_neg(self: u16) -> u16;
// pub fn u16.saturating_shl(self: u16, n: u32) -> u16;
// pub fn u16.saturating_shr(self: u16, n: u32) -> u16;
// pub fn u16.wrapping_add(self: u16, b: u16) -> u16;
// pub fn u16.wrapping_sub(self: u16, b: u16) -> u16;
// pub fn u16.wrapping_mul(self: u16, b: u16) -> u16;
// pub fn u16.wrapping_div(self: u16, b: u16) -> u16;
// pub fn u16.wrapping_rem(self: u16, b: u16) -> u16;
// pub fn u16.wrapping_neg(self: u16) -> u16;
// pub fn u16.wrapping_shl(self: u16, n: u32) -> u16;
// pub fn u16.wrapping_shr(self: u16, n: u32) -> u16;
// pub fn u16.abs_diff(self: u16, b: u16) -> u16;
// pub fn u16.isqrt(self: u16) -> u16;
// pub fn u16.pow(self: u16, e: u32) -> u16;
// pub fn u16.checked_pow(self: u16, e: u32) -> Option(u16);
// pub fn u16.gcd(self: u16, b: u16) -> u16;
// pub fn u16.count_ones(self: u16) -> u32;
// pub fn u16.leading_zeros(self: u16) -> u32;
// pub fn u16.trailing_zeros(self: u16) -> u32;
// pub fn u16.rotate_left(self: u16, n: u32) -> u16;
// pub fn u16.rotate_right(self: u16, n: u32) -> u16;
// pub fn u16.swap_bytes(self: u16) -> u16;
// pub fn u16.to_le(self: u16) -> u16;
// pub fn u16.to_be(self: u16) -> u16;
// pub fn u16.from_le(x: u16) -> u16;
// pub fn u16.from_be(x: u16) -> u16;
// pub fn u16.min_value() -> u16;
// pub fn u16.max_value() -> u16;
// pub fn u16.checked_from(I: type, x: I) -> Option(u16) where Integer(I);

// ---- u32 ----

// pub fn u32.checked_add(self: u32, b: u32) -> Option(u32);
// pub fn u32.checked_sub(self: u32, b: u32) -> Option(u32);
// pub fn u32.checked_mul(self: u32, b: u32) -> Option(u32);
// pub fn u32.checked_div(self: u32, b: u32) -> Option(u32);
// pub fn u32.checked_rem(self: u32, b: u32) -> Option(u32);
// pub fn u32.checked_neg(self: u32) -> Option(u32);
// pub fn u32.checked_shl(self: u32, n: u32) -> Option(u32);
// pub fn u32.checked_shr(self: u32, n: u32) -> Option(u32);
// pub fn u32.saturating_add(self: u32, b: u32) -> u32;
// pub fn u32.saturating_sub(self: u32, b: u32) -> u32;
// pub fn u32.saturating_mul(self: u32, b: u32) -> u32;
// pub fn u32.saturating_div(self: u32, b: u32) -> u32;
// pub fn u32.saturating_rem(self: u32, b: u32) -> u32;
// pub fn u32.saturating_neg(self: u32) -> u32;
// pub fn u32.saturating_shl(self: u32, n: u32) -> u32;
// pub fn u32.saturating_shr(self: u32, n: u32) -> u32;
// pub fn u32.wrapping_add(self: u32, b: u32) -> u32;
// pub fn u32.wrapping_sub(self: u32, b: u32) -> u32;
// pub fn u32.wrapping_mul(self: u32, b: u32) -> u32;
// pub fn u32.wrapping_div(self: u32, b: u32) -> u32;
// pub fn u32.wrapping_rem(self: u32, b: u32) -> u32;
// pub fn u32.wrapping_neg(self: u32) -> u32;
// pub fn u32.wrapping_shl(self: u32, n: u32) -> u32;
// pub fn u32.wrapping_shr(self: u32, n: u32) -> u32;
// pub fn u32.abs_diff(self: u32, b: u32) -> u32;
// pub fn u32.isqrt(self: u32) -> u32;
// pub fn u32.pow(self: u32, e: u32) -> u32;
// pub fn u32.checked_pow(self: u32, e: u32) -> Option(u32);
// pub fn u32.gcd(self: u32, b: u32) -> u32;
// pub fn u32.count_ones(self: u32) -> u32;
// pub fn u32.leading_zeros(self: u32) -> u32;
// pub fn u32.trailing_zeros(self: u32) -> u32;
// pub fn u32.rotate_left(self: u32, n: u32) -> u32;
// pub fn u32.rotate_right(self: u32, n: u32) -> u32;
// pub fn u32.swap_bytes(self: u32) -> u32;
// pub fn u32.to_le(self: u32) -> u32;
// pub fn u32.to_be(self: u32) -> u32;
// pub fn u32.from_le(x: u32) -> u32;
// pub fn u32.from_be(x: u32) -> u32;
// pub fn u32.min_value() -> u32;
// pub fn u32.max_value() -> u32;
// pub fn u32.checked_from(I: type, x: I) -> Option(u32) where Integer(I);

// ---- u64 ----

// pub fn u64.checked_add(self: u64, b: u64) -> Option(u64);
// pub fn u64.checked_sub(self: u64, b: u64) -> Option(u64);
// pub fn u64.checked_mul(self: u64, b: u64) -> Option(u64);
// pub fn u64.checked_div(self: u64, b: u64) -> Option(u64);
// pub fn u64.checked_rem(self: u64, b: u64) -> Option(u64);
// pub fn u64.checked_neg(self: u64) -> Option(u64);
// pub fn u64.checked_shl(self: u64, n: u32) -> Option(u64);
// pub fn u64.checked_shr(self: u64, n: u32) -> Option(u64);
// pub fn u64.saturating_add(self: u64, b: u64) -> u64;
// pub fn u64.saturating_sub(self: u64, b: u64) -> u64;
// pub fn u64.saturating_mul(self: u64, b: u64) -> u64;
// pub fn u64.saturating_div(self: u64, b: u64) -> u64;
// pub fn u64.saturating_rem(self: u64, b: u64) -> u64;
// pub fn u64.saturating_neg(self: u64) -> u64;
// pub fn u64.saturating_shl(self: u64, n: u32) -> u64;
// pub fn u64.saturating_shr(self: u64, n: u32) -> u64;
// pub fn u64.wrapping_add(self: u64, b: u64) -> u64;
// pub fn u64.wrapping_sub(self: u64, b: u64) -> u64;
// pub fn u64.wrapping_mul(self: u64, b: u64) -> u64;
// pub fn u64.wrapping_div(self: u64, b: u64) -> u64;
// pub fn u64.wrapping_rem(self: u64, b: u64) -> u64;
// pub fn u64.wrapping_neg(self: u64) -> u64;
// pub fn u64.wrapping_shl(self: u64, n: u32) -> u64;
// pub fn u64.wrapping_shr(self: u64, n: u32) -> u64;
// pub fn u64.abs_diff(self: u64, b: u64) -> u64;
// pub fn u64.isqrt(self: u64) -> u64;
// pub fn u64.pow(self: u64, e: u32) -> u64;
// pub fn u64.checked_pow(self: u64, e: u32) -> Option(u64);
// pub fn u64.gcd(self: u64, b: u64) -> u64;
// pub fn u64.count_ones(self: u64) -> u32;
// pub fn u64.leading_zeros(self: u64) -> u32;
// pub fn u64.trailing_zeros(self: u64) -> u32;
// pub fn u64.rotate_left(self: u64, n: u32) -> u64;
// pub fn u64.rotate_right(self: u64, n: u32) -> u64;
// pub fn u64.swap_bytes(self: u64) -> u64;
// pub fn u64.to_le(self: u64) -> u64;
// pub fn u64.to_be(self: u64) -> u64;
// pub fn u64.from_le(x: u64) -> u64;
// pub fn u64.from_be(x: u64) -> u64;
// pub fn u64.min_value() -> u64;
// pub fn u64.max_value() -> u64;
// pub fn u64.checked_from(I: type, x: I) -> Option(u64) where Integer(I);

// ---- usize ----

// pub fn usize.checked_add(self: usize, b: usize) -> Option(usize);
// pub fn usize.checked_sub(self: usize, b: usize) -> Option(usize);
// pub fn usize.checked_mul(self: usize, b: usize) -> Option(usize);
// pub fn usize.checked_div(self: usize, b: usize) -> Option(usize);
// pub fn usize.checked_rem(self: usize, b: usize) -> Option(usize);
// pub fn usize.checked_neg(self: usize) -> Option(usize);
// pub fn usize.checked_shl(self: usize, n: u32) -> Option(usize);
// pub fn usize.checked_shr(self: usize, n: u32) -> Option(usize);
// pub fn usize.saturating_add(self: usize, b: usize) -> usize;
// pub fn usize.saturating_sub(self: usize, b: usize) -> usize;
// pub fn usize.saturating_mul(self: usize, b: usize) -> usize;
// pub fn usize.saturating_div(self: usize, b: usize) -> usize;
// pub fn usize.saturating_rem(self: usize, b: usize) -> usize;
// pub fn usize.saturating_neg(self: usize) -> usize;
// pub fn usize.saturating_shl(self: usize, n: u32) -> usize;
// pub fn usize.saturating_shr(self: usize, n: u32) -> usize;
// pub fn usize.wrapping_add(self: usize, b: usize) -> usize;
// pub fn usize.wrapping_sub(self: usize, b: usize) -> usize;
// pub fn usize.wrapping_mul(self: usize, b: usize) -> usize;
// pub fn usize.wrapping_div(self: usize, b: usize) -> usize;
// pub fn usize.wrapping_rem(self: usize, b: usize) -> usize;
// pub fn usize.wrapping_neg(self: usize) -> usize;
// pub fn usize.wrapping_shl(self: usize, n: u32) -> usize;
// pub fn usize.wrapping_shr(self: usize, n: u32) -> usize;
// pub fn usize.abs_diff(self: usize, b: usize) -> usize;
// pub fn usize.isqrt(self: usize) -> usize;
// pub fn usize.pow(self: usize, e: u32) -> usize;
// pub fn usize.checked_pow(self: usize, e: u32) -> Option(usize);
// pub fn usize.gcd(self: usize, b: usize) -> usize;
// pub fn usize.count_ones(self: usize) -> u32;
// pub fn usize.leading_zeros(self: usize) -> u32;
// pub fn usize.trailing_zeros(self: usize) -> u32;
// pub fn usize.rotate_left(self: usize, n: u32) -> usize;
// pub fn usize.rotate_right(self: usize, n: u32) -> usize;
// pub fn usize.swap_bytes(self: usize) -> usize;
// pub fn usize.to_le(self: usize) -> usize;
// pub fn usize.to_be(self: usize) -> usize;
// pub fn usize.from_le(x: usize) -> usize;
// pub fn usize.from_be(x: usize) -> usize;
// pub fn usize.min_value() -> usize;
// pub fn usize.max_value() -> usize;
// pub fn usize.checked_from(I: type, x: I) -> Option(usize) where Integer(I);

// ---- c_char ----

// pub fn c_char.checked_add(self: c_char, b: c_char) -> Option(c_char);
// pub fn c_char.checked_sub(self: c_char, b: c_char) -> Option(c_char);
// pub fn c_char.checked_mul(self: c_char, b: c_char) -> Option(c_char);
// pub fn c_char.checked_div(self: c_char, b: c_char) -> Option(c_char);
// pub fn c_char.checked_rem(self: c_char, b: c_char) -> Option(c_char);
// pub fn c_char.checked_neg(self: c_char) -> Option(c_char);
// pub fn c_char.checked_shl(self: c_char, n: u32) -> Option(c_char);
// pub fn c_char.checked_shr(self: c_char, n: u32) -> Option(c_char);
// pub fn c_char.saturating_add(self: c_char, b: c_char) -> c_char;
// pub fn c_char.saturating_sub(self: c_char, b: c_char) -> c_char;
// pub fn c_char.saturating_mul(self: c_char, b: c_char) -> c_char;
// pub fn c_char.saturating_div(self: c_char, b: c_char) -> c_char;
// pub fn c_char.saturating_rem(self: c_char, b: c_char) -> c_char;
// pub fn c_char.saturating_neg(self: c_char) -> c_char;
// pub fn c_char.saturating_shl(self: c_char, n: u32) -> c_char;
// pub fn c_char.saturating_shr(self: c_char, n: u32) -> c_char;
// pub fn c_char.wrapping_add(self: c_char, b: c_char) -> c_char;
// pub fn c_char.wrapping_sub(self: c_char, b: c_char) -> c_char;
// pub fn c_char.wrapping_mul(self: c_char, b: c_char) -> c_char;
// pub fn c_char.wrapping_div(self: c_char, b: c_char) -> c_char;
// pub fn c_char.wrapping_rem(self: c_char, b: c_char) -> c_char;
// pub fn c_char.wrapping_neg(self: c_char) -> c_char;
// pub fn c_char.wrapping_shl(self: c_char, n: u32) -> c_char;
// pub fn c_char.wrapping_shr(self: c_char, n: u32) -> c_char;
// pub fn c_char.abs(self: c_char) -> c_char;
// pub fn c_char.checked_abs(self: c_char) -> Option(c_char);
// pub fn c_char.wrapping_abs(self: c_char) -> c_char;
// pub fn c_char.unsigned_abs(self: c_char) -> c_uchar;
// pub fn c_char.abs_diff(self: c_char, b: c_char) -> c_uchar;
// pub fn c_char.isqrt(self: c_char) -> c_char;
// pub fn c_char.pow(self: c_char, e: u32) -> c_char;
// pub fn c_char.checked_pow(self: c_char, e: u32) -> Option(c_char);
// pub fn c_char.count_ones(self: c_char) -> u32;
// pub fn c_char.leading_zeros(self: c_char) -> u32;
// pub fn c_char.trailing_zeros(self: c_char) -> u32;
// pub fn c_char.rotate_left(self: c_char, n: u32) -> c_char;
// pub fn c_char.rotate_right(self: c_char, n: u32) -> c_char;
// pub fn c_char.swap_bytes(self: c_char) -> c_char;
// pub fn c_char.to_le(self: c_char) -> c_char;
// pub fn c_char.to_be(self: c_char) -> c_char;
// pub fn c_char.from_le(x: c_char) -> c_char;
// pub fn c_char.from_be(x: c_char) -> c_char;
// pub fn c_char.min_value() -> c_char;
// pub fn c_char.max_value() -> c_char;
// pub fn c_char.checked_from(I: type, x: I) -> Option(c_char) where Integer(I);

// ---- c_schar ----

// pub fn c_schar.checked_add(self: c_schar, b: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_sub(self: c_schar, b: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_mul(self: c_schar, b: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_div(self: c_schar, b: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_rem(self: c_schar, b: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_neg(self: c_schar) -> Option(c_schar);
// pub fn c_schar.checked_shl(self: c_schar, n: u32) -> Option(c_schar);
// pub fn c_schar.checked_shr(self: c_schar, n: u32) -> Option(c_schar);
// pub fn c_schar.saturating_add(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.saturating_sub(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.saturating_mul(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.saturating_div(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.saturating_rem(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.saturating_neg(self: c_schar) -> c_schar;
// pub fn c_schar.saturating_shl(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.saturating_shr(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.wrapping_add(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.wrapping_sub(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.wrapping_mul(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.wrapping_div(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.wrapping_rem(self: c_schar, b: c_schar) -> c_schar;
// pub fn c_schar.wrapping_neg(self: c_schar) -> c_schar;
// pub fn c_schar.wrapping_shl(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.wrapping_shr(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.abs(self: c_schar) -> c_schar;
// pub fn c_schar.checked_abs(self: c_schar) -> Option(c_schar);
// pub fn c_schar.wrapping_abs(self: c_schar) -> c_schar;
// pub fn c_schar.unsigned_abs(self: c_schar) -> c_uchar;
// pub fn c_schar.abs_diff(self: c_schar, b: c_schar) -> c_uchar;
// pub fn c_schar.isqrt(self: c_schar) -> c_schar;
// pub fn c_schar.pow(self: c_schar, e: u32) -> c_schar;
// pub fn c_schar.checked_pow(self: c_schar, e: u32) -> Option(c_schar);
// pub fn c_schar.count_ones(self: c_schar) -> u32;
// pub fn c_schar.leading_zeros(self: c_schar) -> u32;
// pub fn c_schar.trailing_zeros(self: c_schar) -> u32;
// pub fn c_schar.rotate_left(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.rotate_right(self: c_schar, n: u32) -> c_schar;
// pub fn c_schar.swap_bytes(self: c_schar) -> c_schar;
// pub fn c_schar.to_le(self: c_schar) -> c_schar;
// pub fn c_schar.to_be(self: c_schar) -> c_schar;
// pub fn c_schar.from_le(x: c_schar) -> c_schar;
// pub fn c_schar.from_be(x: c_schar) -> c_schar;
// pub fn c_schar.min_value() -> c_schar;
// pub fn c_schar.max_value() -> c_schar;
// pub fn c_schar.checked_from(I: type, x: I) -> Option(c_schar) where Integer(I);

// ---- c_uchar ----

// pub fn c_uchar.checked_add(self: c_uchar, b: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_sub(self: c_uchar, b: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_mul(self: c_uchar, b: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_div(self: c_uchar, b: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_rem(self: c_uchar, b: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_neg(self: c_uchar) -> Option(c_uchar);
// pub fn c_uchar.checked_shl(self: c_uchar, n: u32) -> Option(c_uchar);
// pub fn c_uchar.checked_shr(self: c_uchar, n: u32) -> Option(c_uchar);
// pub fn c_uchar.saturating_add(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_sub(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_mul(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_div(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_rem(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_neg(self: c_uchar) -> c_uchar;
// pub fn c_uchar.saturating_shl(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.saturating_shr(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.wrapping_add(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_sub(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_mul(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_div(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_rem(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_neg(self: c_uchar) -> c_uchar;
// pub fn c_uchar.wrapping_shl(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.wrapping_shr(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.abs_diff(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.isqrt(self: c_uchar) -> c_uchar;
// pub fn c_uchar.pow(self: c_uchar, e: u32) -> c_uchar;
// pub fn c_uchar.checked_pow(self: c_uchar, e: u32) -> Option(c_uchar);
// pub fn c_uchar.gcd(self: c_uchar, b: c_uchar) -> c_uchar;
// pub fn c_uchar.count_ones(self: c_uchar) -> u32;
// pub fn c_uchar.leading_zeros(self: c_uchar) -> u32;
// pub fn c_uchar.trailing_zeros(self: c_uchar) -> u32;
// pub fn c_uchar.rotate_left(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.rotate_right(self: c_uchar, n: u32) -> c_uchar;
// pub fn c_uchar.swap_bytes(self: c_uchar) -> c_uchar;
// pub fn c_uchar.to_le(self: c_uchar) -> c_uchar;
// pub fn c_uchar.to_be(self: c_uchar) -> c_uchar;
// pub fn c_uchar.from_le(x: c_uchar) -> c_uchar;
// pub fn c_uchar.from_be(x: c_uchar) -> c_uchar;
// pub fn c_uchar.min_value() -> c_uchar;
// pub fn c_uchar.max_value() -> c_uchar;
// pub fn c_uchar.checked_from(I: type, x: I) -> Option(c_uchar) where Integer(I);

// ---- c_short ----

// pub fn c_short.checked_add(self: c_short, b: c_short) -> Option(c_short);
// pub fn c_short.checked_sub(self: c_short, b: c_short) -> Option(c_short);
// pub fn c_short.checked_mul(self: c_short, b: c_short) -> Option(c_short);
// pub fn c_short.checked_div(self: c_short, b: c_short) -> Option(c_short);
// pub fn c_short.checked_rem(self: c_short, b: c_short) -> Option(c_short);
// pub fn c_short.checked_neg(self: c_short) -> Option(c_short);
// pub fn c_short.checked_shl(self: c_short, n: u32) -> Option(c_short);
// pub fn c_short.checked_shr(self: c_short, n: u32) -> Option(c_short);
// pub fn c_short.saturating_add(self: c_short, b: c_short) -> c_short;
// pub fn c_short.saturating_sub(self: c_short, b: c_short) -> c_short;
// pub fn c_short.saturating_mul(self: c_short, b: c_short) -> c_short;
// pub fn c_short.saturating_div(self: c_short, b: c_short) -> c_short;
// pub fn c_short.saturating_rem(self: c_short, b: c_short) -> c_short;
// pub fn c_short.saturating_neg(self: c_short) -> c_short;
// pub fn c_short.saturating_shl(self: c_short, n: u32) -> c_short;
// pub fn c_short.saturating_shr(self: c_short, n: u32) -> c_short;
// pub fn c_short.wrapping_add(self: c_short, b: c_short) -> c_short;
// pub fn c_short.wrapping_sub(self: c_short, b: c_short) -> c_short;
// pub fn c_short.wrapping_mul(self: c_short, b: c_short) -> c_short;
// pub fn c_short.wrapping_div(self: c_short, b: c_short) -> c_short;
// pub fn c_short.wrapping_rem(self: c_short, b: c_short) -> c_short;
// pub fn c_short.wrapping_neg(self: c_short) -> c_short;
// pub fn c_short.wrapping_shl(self: c_short, n: u32) -> c_short;
// pub fn c_short.wrapping_shr(self: c_short, n: u32) -> c_short;
// pub fn c_short.abs(self: c_short) -> c_short;
// pub fn c_short.checked_abs(self: c_short) -> Option(c_short);
// pub fn c_short.wrapping_abs(self: c_short) -> c_short;
// pub fn c_short.unsigned_abs(self: c_short) -> c_ushort;
// pub fn c_short.abs_diff(self: c_short, b: c_short) -> c_ushort;
// pub fn c_short.isqrt(self: c_short) -> c_short;
// pub fn c_short.pow(self: c_short, e: u32) -> c_short;
// pub fn c_short.checked_pow(self: c_short, e: u32) -> Option(c_short);
// pub fn c_short.count_ones(self: c_short) -> u32;
// pub fn c_short.leading_zeros(self: c_short) -> u32;
// pub fn c_short.trailing_zeros(self: c_short) -> u32;
// pub fn c_short.rotate_left(self: c_short, n: u32) -> c_short;
// pub fn c_short.rotate_right(self: c_short, n: u32) -> c_short;
// pub fn c_short.swap_bytes(self: c_short) -> c_short;
// pub fn c_short.to_le(self: c_short) -> c_short;
// pub fn c_short.to_be(self: c_short) -> c_short;
// pub fn c_short.from_le(x: c_short) -> c_short;
// pub fn c_short.from_be(x: c_short) -> c_short;
// pub fn c_short.min_value() -> c_short;
// pub fn c_short.max_value() -> c_short;
// pub fn c_short.checked_from(I: type, x: I) -> Option(c_short) where Integer(I);

// ---- c_ushort ----

// pub fn c_ushort.checked_add(self: c_ushort, b: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_sub(self: c_ushort, b: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_mul(self: c_ushort, b: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_div(self: c_ushort, b: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_rem(self: c_ushort, b: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_neg(self: c_ushort) -> Option(c_ushort);
// pub fn c_ushort.checked_shl(self: c_ushort, n: u32) -> Option(c_ushort);
// pub fn c_ushort.checked_shr(self: c_ushort, n: u32) -> Option(c_ushort);
// pub fn c_ushort.saturating_add(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_sub(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_mul(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_div(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_rem(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_neg(self: c_ushort) -> c_ushort;
// pub fn c_ushort.saturating_shl(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.saturating_shr(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.wrapping_add(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_sub(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_mul(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_div(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_rem(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_neg(self: c_ushort) -> c_ushort;
// pub fn c_ushort.wrapping_shl(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.wrapping_shr(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.abs_diff(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.isqrt(self: c_ushort) -> c_ushort;
// pub fn c_ushort.pow(self: c_ushort, e: u32) -> c_ushort;
// pub fn c_ushort.checked_pow(self: c_ushort, e: u32) -> Option(c_ushort);
// pub fn c_ushort.gcd(self: c_ushort, b: c_ushort) -> c_ushort;
// pub fn c_ushort.count_ones(self: c_ushort) -> u32;
// pub fn c_ushort.leading_zeros(self: c_ushort) -> u32;
// pub fn c_ushort.trailing_zeros(self: c_ushort) -> u32;
// pub fn c_ushort.rotate_left(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.rotate_right(self: c_ushort, n: u32) -> c_ushort;
// pub fn c_ushort.swap_bytes(self: c_ushort) -> c_ushort;
// pub fn c_ushort.to_le(self: c_ushort) -> c_ushort;
// pub fn c_ushort.to_be(self: c_ushort) -> c_ushort;
// pub fn c_ushort.from_le(x: c_ushort) -> c_ushort;
// pub fn c_ushort.from_be(x: c_ushort) -> c_ushort;
// pub fn c_ushort.min_value() -> c_ushort;
// pub fn c_ushort.max_value() -> c_ushort;
// pub fn c_ushort.checked_from(I: type, x: I) -> Option(c_ushort) where Integer(I);

// ---- c_int ----

// pub fn c_int.checked_add(self: c_int, b: c_int) -> Option(c_int);
// pub fn c_int.checked_sub(self: c_int, b: c_int) -> Option(c_int);
// pub fn c_int.checked_mul(self: c_int, b: c_int) -> Option(c_int);
// pub fn c_int.checked_div(self: c_int, b: c_int) -> Option(c_int);
// pub fn c_int.checked_rem(self: c_int, b: c_int) -> Option(c_int);
// pub fn c_int.checked_neg(self: c_int) -> Option(c_int);
// pub fn c_int.checked_shl(self: c_int, n: u32) -> Option(c_int);
// pub fn c_int.checked_shr(self: c_int, n: u32) -> Option(c_int);
// pub fn c_int.saturating_add(self: c_int, b: c_int) -> c_int;
// pub fn c_int.saturating_sub(self: c_int, b: c_int) -> c_int;
// pub fn c_int.saturating_mul(self: c_int, b: c_int) -> c_int;
// pub fn c_int.saturating_div(self: c_int, b: c_int) -> c_int;
// pub fn c_int.saturating_rem(self: c_int, b: c_int) -> c_int;
// pub fn c_int.saturating_neg(self: c_int) -> c_int;
// pub fn c_int.saturating_shl(self: c_int, n: u32) -> c_int;
// pub fn c_int.saturating_shr(self: c_int, n: u32) -> c_int;
// pub fn c_int.wrapping_add(self: c_int, b: c_int) -> c_int;
// pub fn c_int.wrapping_sub(self: c_int, b: c_int) -> c_int;
// pub fn c_int.wrapping_mul(self: c_int, b: c_int) -> c_int;
// pub fn c_int.wrapping_div(self: c_int, b: c_int) -> c_int;
// pub fn c_int.wrapping_rem(self: c_int, b: c_int) -> c_int;
// pub fn c_int.wrapping_neg(self: c_int) -> c_int;
// pub fn c_int.wrapping_shl(self: c_int, n: u32) -> c_int;
// pub fn c_int.wrapping_shr(self: c_int, n: u32) -> c_int;
// pub fn c_int.abs(self: c_int) -> c_int;
// pub fn c_int.checked_abs(self: c_int) -> Option(c_int);
// pub fn c_int.wrapping_abs(self: c_int) -> c_int;
// pub fn c_int.unsigned_abs(self: c_int) -> c_uint;
// pub fn c_int.abs_diff(self: c_int, b: c_int) -> c_uint;
// pub fn c_int.isqrt(self: c_int) -> c_int;
// pub fn c_int.pow(self: c_int, e: u32) -> c_int;
// pub fn c_int.checked_pow(self: c_int, e: u32) -> Option(c_int);
// pub fn c_int.count_ones(self: c_int) -> u32;
// pub fn c_int.leading_zeros(self: c_int) -> u32;
// pub fn c_int.trailing_zeros(self: c_int) -> u32;
// pub fn c_int.rotate_left(self: c_int, n: u32) -> c_int;
// pub fn c_int.rotate_right(self: c_int, n: u32) -> c_int;
// pub fn c_int.swap_bytes(self: c_int) -> c_int;
// pub fn c_int.to_le(self: c_int) -> c_int;
// pub fn c_int.to_be(self: c_int) -> c_int;
// pub fn c_int.from_le(x: c_int) -> c_int;
// pub fn c_int.from_be(x: c_int) -> c_int;
// pub fn c_int.min_value() -> c_int;
// pub fn c_int.max_value() -> c_int;
// pub fn c_int.checked_from(I: type, x: I) -> Option(c_int) where Integer(I);

// ---- c_uint ----

// pub fn c_uint.checked_add(self: c_uint, b: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_sub(self: c_uint, b: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_mul(self: c_uint, b: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_div(self: c_uint, b: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_rem(self: c_uint, b: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_neg(self: c_uint) -> Option(c_uint);
// pub fn c_uint.checked_shl(self: c_uint, n: u32) -> Option(c_uint);
// pub fn c_uint.checked_shr(self: c_uint, n: u32) -> Option(c_uint);
// pub fn c_uint.saturating_add(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.saturating_sub(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.saturating_mul(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.saturating_div(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.saturating_rem(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.saturating_neg(self: c_uint) -> c_uint;
// pub fn c_uint.saturating_shl(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.saturating_shr(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.wrapping_add(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.wrapping_sub(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.wrapping_mul(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.wrapping_div(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.wrapping_rem(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.wrapping_neg(self: c_uint) -> c_uint;
// pub fn c_uint.wrapping_shl(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.wrapping_shr(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.abs_diff(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.isqrt(self: c_uint) -> c_uint;
// pub fn c_uint.pow(self: c_uint, e: u32) -> c_uint;
// pub fn c_uint.checked_pow(self: c_uint, e: u32) -> Option(c_uint);
// pub fn c_uint.gcd(self: c_uint, b: c_uint) -> c_uint;
// pub fn c_uint.count_ones(self: c_uint) -> u32;
// pub fn c_uint.leading_zeros(self: c_uint) -> u32;
// pub fn c_uint.trailing_zeros(self: c_uint) -> u32;
// pub fn c_uint.rotate_left(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.rotate_right(self: c_uint, n: u32) -> c_uint;
// pub fn c_uint.swap_bytes(self: c_uint) -> c_uint;
// pub fn c_uint.to_le(self: c_uint) -> c_uint;
// pub fn c_uint.to_be(self: c_uint) -> c_uint;
// pub fn c_uint.from_le(x: c_uint) -> c_uint;
// pub fn c_uint.from_be(x: c_uint) -> c_uint;
// pub fn c_uint.min_value() -> c_uint;
// pub fn c_uint.max_value() -> c_uint;
// pub fn c_uint.checked_from(I: type, x: I) -> Option(c_uint) where Integer(I);

// ---- c_long ----

// pub fn c_long.checked_add(self: c_long, b: c_long) -> Option(c_long);
// pub fn c_long.checked_sub(self: c_long, b: c_long) -> Option(c_long);
// pub fn c_long.checked_mul(self: c_long, b: c_long) -> Option(c_long);
// pub fn c_long.checked_div(self: c_long, b: c_long) -> Option(c_long);
// pub fn c_long.checked_rem(self: c_long, b: c_long) -> Option(c_long);
// pub fn c_long.checked_neg(self: c_long) -> Option(c_long);
// pub fn c_long.checked_shl(self: c_long, n: u32) -> Option(c_long);
// pub fn c_long.checked_shr(self: c_long, n: u32) -> Option(c_long);
// pub fn c_long.saturating_add(self: c_long, b: c_long) -> c_long;
// pub fn c_long.saturating_sub(self: c_long, b: c_long) -> c_long;
// pub fn c_long.saturating_mul(self: c_long, b: c_long) -> c_long;
// pub fn c_long.saturating_div(self: c_long, b: c_long) -> c_long;
// pub fn c_long.saturating_rem(self: c_long, b: c_long) -> c_long;
// pub fn c_long.saturating_neg(self: c_long) -> c_long;
// pub fn c_long.saturating_shl(self: c_long, n: u32) -> c_long;
// pub fn c_long.saturating_shr(self: c_long, n: u32) -> c_long;
// pub fn c_long.wrapping_add(self: c_long, b: c_long) -> c_long;
// pub fn c_long.wrapping_sub(self: c_long, b: c_long) -> c_long;
// pub fn c_long.wrapping_mul(self: c_long, b: c_long) -> c_long;
// pub fn c_long.wrapping_div(self: c_long, b: c_long) -> c_long;
// pub fn c_long.wrapping_rem(self: c_long, b: c_long) -> c_long;
// pub fn c_long.wrapping_neg(self: c_long) -> c_long;
// pub fn c_long.wrapping_shl(self: c_long, n: u32) -> c_long;
// pub fn c_long.wrapping_shr(self: c_long, n: u32) -> c_long;
// pub fn c_long.abs(self: c_long) -> c_long;
// pub fn c_long.checked_abs(self: c_long) -> Option(c_long);
// pub fn c_long.wrapping_abs(self: c_long) -> c_long;
// pub fn c_long.unsigned_abs(self: c_long) -> c_ulong;
// pub fn c_long.abs_diff(self: c_long, b: c_long) -> c_ulong;
// pub fn c_long.isqrt(self: c_long) -> c_long;
// pub fn c_long.pow(self: c_long, e: u32) -> c_long;
// pub fn c_long.checked_pow(self: c_long, e: u32) -> Option(c_long);
// pub fn c_long.count_ones(self: c_long) -> u32;
// pub fn c_long.leading_zeros(self: c_long) -> u32;
// pub fn c_long.trailing_zeros(self: c_long) -> u32;
// pub fn c_long.rotate_left(self: c_long, n: u32) -> c_long;
// pub fn c_long.rotate_right(self: c_long, n: u32) -> c_long;
// pub fn c_long.swap_bytes(self: c_long) -> c_long;
// pub fn c_long.to_le(self: c_long) -> c_long;
// pub fn c_long.to_be(self: c_long) -> c_long;
// pub fn c_long.from_le(x: c_long) -> c_long;
// pub fn c_long.from_be(x: c_long) -> c_long;
// pub fn c_long.min_value() -> c_long;
// pub fn c_long.max_value() -> c_long;
// pub fn c_long.checked_from(I: type, x: I) -> Option(c_long) where Integer(I);

// ---- c_ulong ----

// pub fn c_ulong.checked_add(self: c_ulong, b: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_sub(self: c_ulong, b: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_mul(self: c_ulong, b: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_div(self: c_ulong, b: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_rem(self: c_ulong, b: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_neg(self: c_ulong) -> Option(c_ulong);
// pub fn c_ulong.checked_shl(self: c_ulong, n: u32) -> Option(c_ulong);
// pub fn c_ulong.checked_shr(self: c_ulong, n: u32) -> Option(c_ulong);
// pub fn c_ulong.saturating_add(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_sub(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_mul(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_div(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_rem(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_neg(self: c_ulong) -> c_ulong;
// pub fn c_ulong.saturating_shl(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.saturating_shr(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.wrapping_add(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_sub(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_mul(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_div(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_rem(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_neg(self: c_ulong) -> c_ulong;
// pub fn c_ulong.wrapping_shl(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.wrapping_shr(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.abs_diff(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.isqrt(self: c_ulong) -> c_ulong;
// pub fn c_ulong.pow(self: c_ulong, e: u32) -> c_ulong;
// pub fn c_ulong.checked_pow(self: c_ulong, e: u32) -> Option(c_ulong);
// pub fn c_ulong.gcd(self: c_ulong, b: c_ulong) -> c_ulong;
// pub fn c_ulong.count_ones(self: c_ulong) -> u32;
// pub fn c_ulong.leading_zeros(self: c_ulong) -> u32;
// pub fn c_ulong.trailing_zeros(self: c_ulong) -> u32;
// pub fn c_ulong.rotate_left(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.rotate_right(self: c_ulong, n: u32) -> c_ulong;
// pub fn c_ulong.swap_bytes(self: c_ulong) -> c_ulong;
// pub fn c_ulong.to_le(self: c_ulong) -> c_ulong;
// pub fn c_ulong.to_be(self: c_ulong) -> c_ulong;
// pub fn c_ulong.from_le(x: c_ulong) -> c_ulong;
// pub fn c_ulong.from_be(x: c_ulong) -> c_ulong;
// pub fn c_ulong.min_value() -> c_ulong;
// pub fn c_ulong.max_value() -> c_ulong;
// pub fn c_ulong.checked_from(I: type, x: I) -> Option(c_ulong) where Integer(I);

// ---- c_longlong ----

// pub fn c_longlong.checked_add(self: c_longlong, b: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_sub(self: c_longlong, b: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_mul(self: c_longlong, b: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_div(self: c_longlong, b: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_rem(self: c_longlong, b: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_neg(self: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.checked_shl(self: c_longlong, n: u32) -> Option(c_longlong);
// pub fn c_longlong.checked_shr(self: c_longlong, n: u32) -> Option(c_longlong);
// pub fn c_longlong.saturating_add(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_sub(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_mul(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_div(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_rem(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_neg(self: c_longlong) -> c_longlong;
// pub fn c_longlong.saturating_shl(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.saturating_shr(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.wrapping_add(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_sub(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_mul(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_div(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_rem(self: c_longlong, b: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_neg(self: c_longlong) -> c_longlong;
// pub fn c_longlong.wrapping_shl(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.wrapping_shr(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.abs(self: c_longlong) -> c_longlong;
// pub fn c_longlong.checked_abs(self: c_longlong) -> Option(c_longlong);
// pub fn c_longlong.wrapping_abs(self: c_longlong) -> c_longlong;
// pub fn c_longlong.unsigned_abs(self: c_longlong) -> c_ulonglong;
// pub fn c_longlong.abs_diff(self: c_longlong, b: c_longlong) -> c_ulonglong;
// pub fn c_longlong.isqrt(self: c_longlong) -> c_longlong;
// pub fn c_longlong.pow(self: c_longlong, e: u32) -> c_longlong;
// pub fn c_longlong.checked_pow(self: c_longlong, e: u32) -> Option(c_longlong);
// pub fn c_longlong.count_ones(self: c_longlong) -> u32;
// pub fn c_longlong.leading_zeros(self: c_longlong) -> u32;
// pub fn c_longlong.trailing_zeros(self: c_longlong) -> u32;
// pub fn c_longlong.rotate_left(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.rotate_right(self: c_longlong, n: u32) -> c_longlong;
// pub fn c_longlong.swap_bytes(self: c_longlong) -> c_longlong;
// pub fn c_longlong.to_le(self: c_longlong) -> c_longlong;
// pub fn c_longlong.to_be(self: c_longlong) -> c_longlong;
// pub fn c_longlong.from_le(x: c_longlong) -> c_longlong;
// pub fn c_longlong.from_be(x: c_longlong) -> c_longlong;
// pub fn c_longlong.min_value() -> c_longlong;
// pub fn c_longlong.max_value() -> c_longlong;
// pub fn c_longlong.checked_from(I: type, x: I) -> Option(c_longlong) where Integer(I);

// ---- c_ulonglong ----

// pub fn c_ulonglong.checked_add(self: c_ulonglong, b: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_sub(self: c_ulonglong, b: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_mul(self: c_ulonglong, b: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_div(self: c_ulonglong, b: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_rem(self: c_ulonglong, b: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_neg(self: c_ulonglong) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_shl(self: c_ulonglong, n: u32) -> Option(c_ulonglong);
// pub fn c_ulonglong.checked_shr(self: c_ulonglong, n: u32) -> Option(c_ulonglong);
// pub fn c_ulonglong.saturating_add(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_sub(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_mul(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_div(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_rem(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_neg(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.saturating_shl(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.saturating_shr(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_add(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_sub(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_mul(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_div(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_rem(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_neg(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_shl(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.wrapping_shr(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.abs_diff(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.isqrt(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.pow(self: c_ulonglong, e: u32) -> c_ulonglong;
// pub fn c_ulonglong.checked_pow(self: c_ulonglong, e: u32) -> Option(c_ulonglong);
// pub fn c_ulonglong.gcd(self: c_ulonglong, b: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.count_ones(self: c_ulonglong) -> u32;
// pub fn c_ulonglong.leading_zeros(self: c_ulonglong) -> u32;
// pub fn c_ulonglong.trailing_zeros(self: c_ulonglong) -> u32;
// pub fn c_ulonglong.rotate_left(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.rotate_right(self: c_ulonglong, n: u32) -> c_ulonglong;
// pub fn c_ulonglong.swap_bytes(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.to_le(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.to_be(self: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.from_le(x: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.from_be(x: c_ulonglong) -> c_ulonglong;
// pub fn c_ulonglong.min_value() -> c_ulonglong;
// pub fn c_ulonglong.max_value() -> c_ulonglong;
// pub fn c_ulonglong.checked_from(I: type, x: I) -> Option(c_ulonglong) where Integer(I);

// ---- c_ssize ----

// pub fn c_ssize.checked_add(self: c_ssize, b: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_sub(self: c_ssize, b: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_mul(self: c_ssize, b: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_div(self: c_ssize, b: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_rem(self: c_ssize, b: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_neg(self: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.checked_shl(self: c_ssize, n: u32) -> Option(c_ssize);
// pub fn c_ssize.checked_shr(self: c_ssize, n: u32) -> Option(c_ssize);
// pub fn c_ssize.saturating_add(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_sub(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_mul(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_div(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_rem(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_neg(self: c_ssize) -> c_ssize;
// pub fn c_ssize.saturating_shl(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.saturating_shr(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.wrapping_add(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_sub(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_mul(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_div(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_rem(self: c_ssize, b: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_neg(self: c_ssize) -> c_ssize;
// pub fn c_ssize.wrapping_shl(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.wrapping_shr(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.abs(self: c_ssize) -> c_ssize;
// pub fn c_ssize.checked_abs(self: c_ssize) -> Option(c_ssize);
// pub fn c_ssize.wrapping_abs(self: c_ssize) -> c_ssize;
// pub fn c_ssize.unsigned_abs(self: c_ssize) -> usize;
// pub fn c_ssize.abs_diff(self: c_ssize, b: c_ssize) -> usize;
// pub fn c_ssize.isqrt(self: c_ssize) -> c_ssize;
// pub fn c_ssize.pow(self: c_ssize, e: u32) -> c_ssize;
// pub fn c_ssize.checked_pow(self: c_ssize, e: u32) -> Option(c_ssize);
// pub fn c_ssize.count_ones(self: c_ssize) -> u32;
// pub fn c_ssize.leading_zeros(self: c_ssize) -> u32;
// pub fn c_ssize.trailing_zeros(self: c_ssize) -> u32;
// pub fn c_ssize.rotate_left(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.rotate_right(self: c_ssize, n: u32) -> c_ssize;
// pub fn c_ssize.swap_bytes(self: c_ssize) -> c_ssize;
// pub fn c_ssize.to_le(self: c_ssize) -> c_ssize;
// pub fn c_ssize.to_be(self: c_ssize) -> c_ssize;
// pub fn c_ssize.from_le(x: c_ssize) -> c_ssize;
// pub fn c_ssize.from_be(x: c_ssize) -> c_ssize;
// pub fn c_ssize.min_value() -> c_ssize;
// pub fn c_ssize.max_value() -> c_ssize;
// pub fn c_ssize.checked_from(I: type, x: I) -> Option(c_ssize) where Integer(I);

// ---- the comparison satisfactions (generics.md §4, Q140) ----
//
// The operators lower to PartialEq.equals and PartialOrd.lt/le with borrowed
// operands (language §7.1, Q140); the bound functions are intrinsic, and a
// primitive operand lowers inline to the C == and < operators.  bool has
// PartialEq only: it has no ordering and no PartialOrd/Ord satisfaction
// (Q191, decision R3-5).  char has both, and every type here also has Eq
// and Ord in laws.sc.  The floats are in prelude/floats.sc and satisfy only
// the partial requirements (NaN, generics.md §4); ptr(T) and function
// values have the built-in == and no satisfaction at all (Q136).

pub fn i8_equals(a: ref(i8), b: ref(i8)) -> bool;
satisfy PartialEq(i8) { const equals = i8_equals; }

pub fn i8_lt(a: ref(i8), b: ref(i8)) -> bool;
pub fn i8_le(a: ref(i8), b: ref(i8)) -> bool;
satisfy PartialOrd(i8) { const lt = i8_lt; const le = i8_le; }

pub fn i16_equals(a: ref(i16), b: ref(i16)) -> bool;
satisfy PartialEq(i16) { const equals = i16_equals; }

pub fn i16_lt(a: ref(i16), b: ref(i16)) -> bool;
pub fn i16_le(a: ref(i16), b: ref(i16)) -> bool;
satisfy PartialOrd(i16) { const lt = i16_lt; const le = i16_le; }

pub fn i32_equals(a: ref(i32), b: ref(i32)) -> bool;
satisfy PartialEq(i32) { const equals = i32_equals; }

pub fn i32_lt(a: ref(i32), b: ref(i32)) -> bool;
pub fn i32_le(a: ref(i32), b: ref(i32)) -> bool;
satisfy PartialOrd(i32) { const lt = i32_lt; const le = i32_le; }

pub fn i64_equals(a: ref(i64), b: ref(i64)) -> bool;
satisfy PartialEq(i64) { const equals = i64_equals; }

pub fn i64_lt(a: ref(i64), b: ref(i64)) -> bool;
pub fn i64_le(a: ref(i64), b: ref(i64)) -> bool;
satisfy PartialOrd(i64) { const lt = i64_lt; const le = i64_le; }

pub fn isize_equals(a: ref(isize), b: ref(isize)) -> bool;
satisfy PartialEq(isize) { const equals = isize_equals; }

pub fn isize_lt(a: ref(isize), b: ref(isize)) -> bool;
pub fn isize_le(a: ref(isize), b: ref(isize)) -> bool;
satisfy PartialOrd(isize) { const lt = isize_lt; const le = isize_le; }

pub fn u8_equals(a: ref(u8), b: ref(u8)) -> bool;
satisfy PartialEq(u8) { const equals = u8_equals; }

pub fn u8_lt(a: ref(u8), b: ref(u8)) -> bool;
pub fn u8_le(a: ref(u8), b: ref(u8)) -> bool;
satisfy PartialOrd(u8) { const lt = u8_lt; const le = u8_le; }

pub fn u16_equals(a: ref(u16), b: ref(u16)) -> bool;
satisfy PartialEq(u16) { const equals = u16_equals; }

pub fn u16_lt(a: ref(u16), b: ref(u16)) -> bool;
pub fn u16_le(a: ref(u16), b: ref(u16)) -> bool;
satisfy PartialOrd(u16) { const lt = u16_lt; const le = u16_le; }

pub fn u32_equals(a: ref(u32), b: ref(u32)) -> bool;
satisfy PartialEq(u32) { const equals = u32_equals; }

pub fn u32_lt(a: ref(u32), b: ref(u32)) -> bool;
pub fn u32_le(a: ref(u32), b: ref(u32)) -> bool;
satisfy PartialOrd(u32) { const lt = u32_lt; const le = u32_le; }

pub fn u64_equals(a: ref(u64), b: ref(u64)) -> bool;
satisfy PartialEq(u64) { const equals = u64_equals; }

pub fn u64_lt(a: ref(u64), b: ref(u64)) -> bool;
pub fn u64_le(a: ref(u64), b: ref(u64)) -> bool;
satisfy PartialOrd(u64) { const lt = u64_lt; const le = u64_le; }

pub fn usize_equals(a: ref(usize), b: ref(usize)) -> bool;
satisfy PartialEq(usize) { const equals = usize_equals; }

pub fn usize_lt(a: ref(usize), b: ref(usize)) -> bool;
pub fn usize_le(a: ref(usize), b: ref(usize)) -> bool;
satisfy PartialOrd(usize) { const lt = usize_lt; const le = usize_le; }

pub fn c_char_equals(a: ref(c_char), b: ref(c_char)) -> bool;
satisfy PartialEq(c_char) { const equals = c_char_equals; }

pub fn c_char_lt(a: ref(c_char), b: ref(c_char)) -> bool;
pub fn c_char_le(a: ref(c_char), b: ref(c_char)) -> bool;
satisfy PartialOrd(c_char) { const lt = c_char_lt; const le = c_char_le; }

pub fn c_schar_equals(a: ref(c_schar), b: ref(c_schar)) -> bool;
satisfy PartialEq(c_schar) { const equals = c_schar_equals; }

pub fn c_schar_lt(a: ref(c_schar), b: ref(c_schar)) -> bool;
pub fn c_schar_le(a: ref(c_schar), b: ref(c_schar)) -> bool;
satisfy PartialOrd(c_schar) { const lt = c_schar_lt; const le = c_schar_le; }

pub fn c_uchar_equals(a: ref(c_uchar), b: ref(c_uchar)) -> bool;
satisfy PartialEq(c_uchar) { const equals = c_uchar_equals; }

pub fn c_uchar_lt(a: ref(c_uchar), b: ref(c_uchar)) -> bool;
pub fn c_uchar_le(a: ref(c_uchar), b: ref(c_uchar)) -> bool;
satisfy PartialOrd(c_uchar) { const lt = c_uchar_lt; const le = c_uchar_le; }

pub fn c_short_equals(a: ref(c_short), b: ref(c_short)) -> bool;
satisfy PartialEq(c_short) { const equals = c_short_equals; }

pub fn c_short_lt(a: ref(c_short), b: ref(c_short)) -> bool;
pub fn c_short_le(a: ref(c_short), b: ref(c_short)) -> bool;
satisfy PartialOrd(c_short) { const lt = c_short_lt; const le = c_short_le; }

pub fn c_ushort_equals(a: ref(c_ushort), b: ref(c_ushort)) -> bool;
satisfy PartialEq(c_ushort) { const equals = c_ushort_equals; }

pub fn c_ushort_lt(a: ref(c_ushort), b: ref(c_ushort)) -> bool;
pub fn c_ushort_le(a: ref(c_ushort), b: ref(c_ushort)) -> bool;
satisfy PartialOrd(c_ushort) { const lt = c_ushort_lt; const le = c_ushort_le; }

pub fn c_int_equals(a: ref(c_int), b: ref(c_int)) -> bool;
satisfy PartialEq(c_int) { const equals = c_int_equals; }

pub fn c_int_lt(a: ref(c_int), b: ref(c_int)) -> bool;
pub fn c_int_le(a: ref(c_int), b: ref(c_int)) -> bool;
satisfy PartialOrd(c_int) { const lt = c_int_lt; const le = c_int_le; }

pub fn c_uint_equals(a: ref(c_uint), b: ref(c_uint)) -> bool;
satisfy PartialEq(c_uint) { const equals = c_uint_equals; }

pub fn c_uint_lt(a: ref(c_uint), b: ref(c_uint)) -> bool;
pub fn c_uint_le(a: ref(c_uint), b: ref(c_uint)) -> bool;
satisfy PartialOrd(c_uint) { const lt = c_uint_lt; const le = c_uint_le; }

pub fn c_long_equals(a: ref(c_long), b: ref(c_long)) -> bool;
satisfy PartialEq(c_long) { const equals = c_long_equals; }

pub fn c_long_lt(a: ref(c_long), b: ref(c_long)) -> bool;
pub fn c_long_le(a: ref(c_long), b: ref(c_long)) -> bool;
satisfy PartialOrd(c_long) { const lt = c_long_lt; const le = c_long_le; }

pub fn c_ulong_equals(a: ref(c_ulong), b: ref(c_ulong)) -> bool;
satisfy PartialEq(c_ulong) { const equals = c_ulong_equals; }

pub fn c_ulong_lt(a: ref(c_ulong), b: ref(c_ulong)) -> bool;
pub fn c_ulong_le(a: ref(c_ulong), b: ref(c_ulong)) -> bool;
satisfy PartialOrd(c_ulong) { const lt = c_ulong_lt; const le = c_ulong_le; }

pub fn c_longlong_equals(a: ref(c_longlong), b: ref(c_longlong)) -> bool;
satisfy PartialEq(c_longlong) { const equals = c_longlong_equals; }

pub fn c_longlong_lt(a: ref(c_longlong), b: ref(c_longlong)) -> bool;
pub fn c_longlong_le(a: ref(c_longlong), b: ref(c_longlong)) -> bool;
satisfy PartialOrd(c_longlong) { const lt = c_longlong_lt; const le = c_longlong_le; }

pub fn c_ulonglong_equals(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> bool;
satisfy PartialEq(c_ulonglong) { const equals = c_ulonglong_equals; }

pub fn c_ulonglong_lt(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> bool;
pub fn c_ulonglong_le(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> bool;
satisfy PartialOrd(c_ulonglong) { const lt = c_ulonglong_lt; const le = c_ulonglong_le; }

pub fn c_ssize_equals(a: ref(c_ssize), b: ref(c_ssize)) -> bool;
satisfy PartialEq(c_ssize) { const equals = c_ssize_equals; }

pub fn c_ssize_lt(a: ref(c_ssize), b: ref(c_ssize)) -> bool;
pub fn c_ssize_le(a: ref(c_ssize), b: ref(c_ssize)) -> bool;
satisfy PartialOrd(c_ssize) { const lt = c_ssize_lt; const le = c_ssize_le; }

pub fn char_equals(a: ref(char), b: ref(char)) -> bool;
satisfy PartialEq(char) { const equals = char_equals; }

pub fn char_lt(a: ref(char), b: ref(char)) -> bool;
pub fn char_le(a: ref(char), b: ref(char)) -> bool;
satisfy PartialOrd(char) { const lt = char_lt; const le = char_le; }

pub fn bool_equals(a: ref(bool), b: ref(bool)) -> bool;
satisfy PartialEq(bool) { const equals = bool_equals; }

// ---- the arithmetic satisfactions (generics.md §4, Q140) ----
//
// The operators lower to Add/Sub/Mul/Div/Rem with shared-borrow operands
// (language §7.1, Q140); the bound functions are intrinsic, and a primitive
// operand lowers inline to the C operator.  Every integer type here has all
// five, as language §13.2/§7.1 says for the c_* types too; bool, char and
// the floats have no Rem (language §7.1), and the floats satisfy Add..Div
// in prelude/floats.sc.

pub fn i8_add(a: ref(i8), b: ref(i8)) -> i8;
pub fn i8_sub(a: ref(i8), b: ref(i8)) -> i8;
pub fn i8_mul(a: ref(i8), b: ref(i8)) -> i8;
pub fn i8_div(a: ref(i8), b: ref(i8)) -> i8;
pub fn i8_rem(a: ref(i8), b: ref(i8)) -> i8;
satisfy Add(i8) { const add = i8_add; }
satisfy Sub(i8) { const sub = i8_sub; }
satisfy Mul(i8) { const mul = i8_mul; }
satisfy Div(i8) { const div = i8_div; }
satisfy Rem(i8) { const rem = i8_rem; }

pub fn i16_add(a: ref(i16), b: ref(i16)) -> i16;
pub fn i16_sub(a: ref(i16), b: ref(i16)) -> i16;
pub fn i16_mul(a: ref(i16), b: ref(i16)) -> i16;
pub fn i16_div(a: ref(i16), b: ref(i16)) -> i16;
pub fn i16_rem(a: ref(i16), b: ref(i16)) -> i16;
satisfy Add(i16) { const add = i16_add; }
satisfy Sub(i16) { const sub = i16_sub; }
satisfy Mul(i16) { const mul = i16_mul; }
satisfy Div(i16) { const div = i16_div; }
satisfy Rem(i16) { const rem = i16_rem; }

pub fn i32_add(a: ref(i32), b: ref(i32)) -> i32;
pub fn i32_sub(a: ref(i32), b: ref(i32)) -> i32;
pub fn i32_mul(a: ref(i32), b: ref(i32)) -> i32;
pub fn i32_div(a: ref(i32), b: ref(i32)) -> i32;
pub fn i32_rem(a: ref(i32), b: ref(i32)) -> i32;
satisfy Add(i32) { const add = i32_add; }
satisfy Sub(i32) { const sub = i32_sub; }
satisfy Mul(i32) { const mul = i32_mul; }
satisfy Div(i32) { const div = i32_div; }
satisfy Rem(i32) { const rem = i32_rem; }

pub fn i64_add(a: ref(i64), b: ref(i64)) -> i64;
pub fn i64_sub(a: ref(i64), b: ref(i64)) -> i64;
pub fn i64_mul(a: ref(i64), b: ref(i64)) -> i64;
pub fn i64_div(a: ref(i64), b: ref(i64)) -> i64;
pub fn i64_rem(a: ref(i64), b: ref(i64)) -> i64;
satisfy Add(i64) { const add = i64_add; }
satisfy Sub(i64) { const sub = i64_sub; }
satisfy Mul(i64) { const mul = i64_mul; }
satisfy Div(i64) { const div = i64_div; }
satisfy Rem(i64) { const rem = i64_rem; }

pub fn isize_add(a: ref(isize), b: ref(isize)) -> isize;
pub fn isize_sub(a: ref(isize), b: ref(isize)) -> isize;
pub fn isize_mul(a: ref(isize), b: ref(isize)) -> isize;
pub fn isize_div(a: ref(isize), b: ref(isize)) -> isize;
pub fn isize_rem(a: ref(isize), b: ref(isize)) -> isize;
satisfy Add(isize) { const add = isize_add; }
satisfy Sub(isize) { const sub = isize_sub; }
satisfy Mul(isize) { const mul = isize_mul; }
satisfy Div(isize) { const div = isize_div; }
satisfy Rem(isize) { const rem = isize_rem; }

pub fn u8_add(a: ref(u8), b: ref(u8)) -> u8;
pub fn u8_sub(a: ref(u8), b: ref(u8)) -> u8;
pub fn u8_mul(a: ref(u8), b: ref(u8)) -> u8;
pub fn u8_div(a: ref(u8), b: ref(u8)) -> u8;
pub fn u8_rem(a: ref(u8), b: ref(u8)) -> u8;
satisfy Add(u8) { const add = u8_add; }
satisfy Sub(u8) { const sub = u8_sub; }
satisfy Mul(u8) { const mul = u8_mul; }
satisfy Div(u8) { const div = u8_div; }
satisfy Rem(u8) { const rem = u8_rem; }

pub fn u16_add(a: ref(u16), b: ref(u16)) -> u16;
pub fn u16_sub(a: ref(u16), b: ref(u16)) -> u16;
pub fn u16_mul(a: ref(u16), b: ref(u16)) -> u16;
pub fn u16_div(a: ref(u16), b: ref(u16)) -> u16;
pub fn u16_rem(a: ref(u16), b: ref(u16)) -> u16;
satisfy Add(u16) { const add = u16_add; }
satisfy Sub(u16) { const sub = u16_sub; }
satisfy Mul(u16) { const mul = u16_mul; }
satisfy Div(u16) { const div = u16_div; }
satisfy Rem(u16) { const rem = u16_rem; }

pub fn u32_add(a: ref(u32), b: ref(u32)) -> u32;
pub fn u32_sub(a: ref(u32), b: ref(u32)) -> u32;
pub fn u32_mul(a: ref(u32), b: ref(u32)) -> u32;
pub fn u32_div(a: ref(u32), b: ref(u32)) -> u32;
pub fn u32_rem(a: ref(u32), b: ref(u32)) -> u32;
satisfy Add(u32) { const add = u32_add; }
satisfy Sub(u32) { const sub = u32_sub; }
satisfy Mul(u32) { const mul = u32_mul; }
satisfy Div(u32) { const div = u32_div; }
satisfy Rem(u32) { const rem = u32_rem; }

pub fn u64_add(a: ref(u64), b: ref(u64)) -> u64;
pub fn u64_sub(a: ref(u64), b: ref(u64)) -> u64;
pub fn u64_mul(a: ref(u64), b: ref(u64)) -> u64;
pub fn u64_div(a: ref(u64), b: ref(u64)) -> u64;
pub fn u64_rem(a: ref(u64), b: ref(u64)) -> u64;
satisfy Add(u64) { const add = u64_add; }
satisfy Sub(u64) { const sub = u64_sub; }
satisfy Mul(u64) { const mul = u64_mul; }
satisfy Div(u64) { const div = u64_div; }
satisfy Rem(u64) { const rem = u64_rem; }

pub fn usize_add(a: ref(usize), b: ref(usize)) -> usize;
pub fn usize_sub(a: ref(usize), b: ref(usize)) -> usize;
pub fn usize_mul(a: ref(usize), b: ref(usize)) -> usize;
pub fn usize_div(a: ref(usize), b: ref(usize)) -> usize;
pub fn usize_rem(a: ref(usize), b: ref(usize)) -> usize;
satisfy Add(usize) { const add = usize_add; }
satisfy Sub(usize) { const sub = usize_sub; }
satisfy Mul(usize) { const mul = usize_mul; }
satisfy Div(usize) { const div = usize_div; }
satisfy Rem(usize) { const rem = usize_rem; }

pub fn c_char_add(a: ref(c_char), b: ref(c_char)) -> c_char;
pub fn c_char_sub(a: ref(c_char), b: ref(c_char)) -> c_char;
pub fn c_char_mul(a: ref(c_char), b: ref(c_char)) -> c_char;
pub fn c_char_div(a: ref(c_char), b: ref(c_char)) -> c_char;
pub fn c_char_rem(a: ref(c_char), b: ref(c_char)) -> c_char;
satisfy Add(c_char) { const add = c_char_add; }
satisfy Sub(c_char) { const sub = c_char_sub; }
satisfy Mul(c_char) { const mul = c_char_mul; }
satisfy Div(c_char) { const div = c_char_div; }
satisfy Rem(c_char) { const rem = c_char_rem; }

pub fn c_schar_add(a: ref(c_schar), b: ref(c_schar)) -> c_schar;
pub fn c_schar_sub(a: ref(c_schar), b: ref(c_schar)) -> c_schar;
pub fn c_schar_mul(a: ref(c_schar), b: ref(c_schar)) -> c_schar;
pub fn c_schar_div(a: ref(c_schar), b: ref(c_schar)) -> c_schar;
pub fn c_schar_rem(a: ref(c_schar), b: ref(c_schar)) -> c_schar;
satisfy Add(c_schar) { const add = c_schar_add; }
satisfy Sub(c_schar) { const sub = c_schar_sub; }
satisfy Mul(c_schar) { const mul = c_schar_mul; }
satisfy Div(c_schar) { const div = c_schar_div; }
satisfy Rem(c_schar) { const rem = c_schar_rem; }

pub fn c_uchar_add(a: ref(c_uchar), b: ref(c_uchar)) -> c_uchar;
pub fn c_uchar_sub(a: ref(c_uchar), b: ref(c_uchar)) -> c_uchar;
pub fn c_uchar_mul(a: ref(c_uchar), b: ref(c_uchar)) -> c_uchar;
pub fn c_uchar_div(a: ref(c_uchar), b: ref(c_uchar)) -> c_uchar;
pub fn c_uchar_rem(a: ref(c_uchar), b: ref(c_uchar)) -> c_uchar;
satisfy Add(c_uchar) { const add = c_uchar_add; }
satisfy Sub(c_uchar) { const sub = c_uchar_sub; }
satisfy Mul(c_uchar) { const mul = c_uchar_mul; }
satisfy Div(c_uchar) { const div = c_uchar_div; }
satisfy Rem(c_uchar) { const rem = c_uchar_rem; }

pub fn c_short_add(a: ref(c_short), b: ref(c_short)) -> c_short;
pub fn c_short_sub(a: ref(c_short), b: ref(c_short)) -> c_short;
pub fn c_short_mul(a: ref(c_short), b: ref(c_short)) -> c_short;
pub fn c_short_div(a: ref(c_short), b: ref(c_short)) -> c_short;
pub fn c_short_rem(a: ref(c_short), b: ref(c_short)) -> c_short;
satisfy Add(c_short) { const add = c_short_add; }
satisfy Sub(c_short) { const sub = c_short_sub; }
satisfy Mul(c_short) { const mul = c_short_mul; }
satisfy Div(c_short) { const div = c_short_div; }
satisfy Rem(c_short) { const rem = c_short_rem; }

pub fn c_ushort_add(a: ref(c_ushort), b: ref(c_ushort)) -> c_ushort;
pub fn c_ushort_sub(a: ref(c_ushort), b: ref(c_ushort)) -> c_ushort;
pub fn c_ushort_mul(a: ref(c_ushort), b: ref(c_ushort)) -> c_ushort;
pub fn c_ushort_div(a: ref(c_ushort), b: ref(c_ushort)) -> c_ushort;
pub fn c_ushort_rem(a: ref(c_ushort), b: ref(c_ushort)) -> c_ushort;
satisfy Add(c_ushort) { const add = c_ushort_add; }
satisfy Sub(c_ushort) { const sub = c_ushort_sub; }
satisfy Mul(c_ushort) { const mul = c_ushort_mul; }
satisfy Div(c_ushort) { const div = c_ushort_div; }
satisfy Rem(c_ushort) { const rem = c_ushort_rem; }

pub fn c_int_add(a: ref(c_int), b: ref(c_int)) -> c_int;
pub fn c_int_sub(a: ref(c_int), b: ref(c_int)) -> c_int;
pub fn c_int_mul(a: ref(c_int), b: ref(c_int)) -> c_int;
pub fn c_int_div(a: ref(c_int), b: ref(c_int)) -> c_int;
pub fn c_int_rem(a: ref(c_int), b: ref(c_int)) -> c_int;
satisfy Add(c_int) { const add = c_int_add; }
satisfy Sub(c_int) { const sub = c_int_sub; }
satisfy Mul(c_int) { const mul = c_int_mul; }
satisfy Div(c_int) { const div = c_int_div; }
satisfy Rem(c_int) { const rem = c_int_rem; }

pub fn c_uint_add(a: ref(c_uint), b: ref(c_uint)) -> c_uint;
pub fn c_uint_sub(a: ref(c_uint), b: ref(c_uint)) -> c_uint;
pub fn c_uint_mul(a: ref(c_uint), b: ref(c_uint)) -> c_uint;
pub fn c_uint_div(a: ref(c_uint), b: ref(c_uint)) -> c_uint;
pub fn c_uint_rem(a: ref(c_uint), b: ref(c_uint)) -> c_uint;
satisfy Add(c_uint) { const add = c_uint_add; }
satisfy Sub(c_uint) { const sub = c_uint_sub; }
satisfy Mul(c_uint) { const mul = c_uint_mul; }
satisfy Div(c_uint) { const div = c_uint_div; }
satisfy Rem(c_uint) { const rem = c_uint_rem; }

pub fn c_long_add(a: ref(c_long), b: ref(c_long)) -> c_long;
pub fn c_long_sub(a: ref(c_long), b: ref(c_long)) -> c_long;
pub fn c_long_mul(a: ref(c_long), b: ref(c_long)) -> c_long;
pub fn c_long_div(a: ref(c_long), b: ref(c_long)) -> c_long;
pub fn c_long_rem(a: ref(c_long), b: ref(c_long)) -> c_long;
satisfy Add(c_long) { const add = c_long_add; }
satisfy Sub(c_long) { const sub = c_long_sub; }
satisfy Mul(c_long) { const mul = c_long_mul; }
satisfy Div(c_long) { const div = c_long_div; }
satisfy Rem(c_long) { const rem = c_long_rem; }

pub fn c_ulong_add(a: ref(c_ulong), b: ref(c_ulong)) -> c_ulong;
pub fn c_ulong_sub(a: ref(c_ulong), b: ref(c_ulong)) -> c_ulong;
pub fn c_ulong_mul(a: ref(c_ulong), b: ref(c_ulong)) -> c_ulong;
pub fn c_ulong_div(a: ref(c_ulong), b: ref(c_ulong)) -> c_ulong;
pub fn c_ulong_rem(a: ref(c_ulong), b: ref(c_ulong)) -> c_ulong;
satisfy Add(c_ulong) { const add = c_ulong_add; }
satisfy Sub(c_ulong) { const sub = c_ulong_sub; }
satisfy Mul(c_ulong) { const mul = c_ulong_mul; }
satisfy Div(c_ulong) { const div = c_ulong_div; }
satisfy Rem(c_ulong) { const rem = c_ulong_rem; }

pub fn c_longlong_add(a: ref(c_longlong), b: ref(c_longlong)) -> c_longlong;
pub fn c_longlong_sub(a: ref(c_longlong), b: ref(c_longlong)) -> c_longlong;
pub fn c_longlong_mul(a: ref(c_longlong), b: ref(c_longlong)) -> c_longlong;
pub fn c_longlong_div(a: ref(c_longlong), b: ref(c_longlong)) -> c_longlong;
pub fn c_longlong_rem(a: ref(c_longlong), b: ref(c_longlong)) -> c_longlong;
satisfy Add(c_longlong) { const add = c_longlong_add; }
satisfy Sub(c_longlong) { const sub = c_longlong_sub; }
satisfy Mul(c_longlong) { const mul = c_longlong_mul; }
satisfy Div(c_longlong) { const div = c_longlong_div; }
satisfy Rem(c_longlong) { const rem = c_longlong_rem; }

pub fn c_ulonglong_add(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> c_ulonglong;
pub fn c_ulonglong_sub(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> c_ulonglong;
pub fn c_ulonglong_mul(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> c_ulonglong;
pub fn c_ulonglong_div(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> c_ulonglong;
pub fn c_ulonglong_rem(a: ref(c_ulonglong), b: ref(c_ulonglong)) -> c_ulonglong;
satisfy Add(c_ulonglong) { const add = c_ulonglong_add; }
satisfy Sub(c_ulonglong) { const sub = c_ulonglong_sub; }
satisfy Mul(c_ulonglong) { const mul = c_ulonglong_mul; }
satisfy Div(c_ulonglong) { const div = c_ulonglong_div; }
satisfy Rem(c_ulonglong) { const rem = c_ulonglong_rem; }

pub fn c_ssize_add(a: ref(c_ssize), b: ref(c_ssize)) -> c_ssize;
pub fn c_ssize_sub(a: ref(c_ssize), b: ref(c_ssize)) -> c_ssize;
pub fn c_ssize_mul(a: ref(c_ssize), b: ref(c_ssize)) -> c_ssize;
pub fn c_ssize_div(a: ref(c_ssize), b: ref(c_ssize)) -> c_ssize;
pub fn c_ssize_rem(a: ref(c_ssize), b: ref(c_ssize)) -> c_ssize;
satisfy Add(c_ssize) { const add = c_ssize_add; }
satisfy Sub(c_ssize) { const sub = c_ssize_sub; }
satisfy Mul(c_ssize) { const mul = c_ssize_mul; }
satisfy Div(c_ssize) { const div = c_ssize_div; }
satisfy Rem(c_ssize) { const rem = c_ssize_rem; }
