// Compile-time integer arithmetic keeps the language's signed/unsigned reading
// (CT-C1).  The interpreter stores an unsigned value with the top bit set as a
// negative int64_t, so `u64.max_value() / 2` used to take the signed path: the
// quotient was 0 instead of 2^63-1, `max % 3` was -1 instead of 0, and
// `max < 0` was true.  The same reading reached the signed INT64_MIN / -1,
// which is undefined C: `((1 as u64) << 63) / u64.max_value()` aborted the
// compiler under the default UBSan build.
//
// Also checked here: the narrow MIN / -1 guard (it compared a sign-extended
// value with +2^(bits-1), so it never fired below 64 bits), `%`, unary minus,
// the two shift directions and a narrowing conversion.
use m = include("../../std/meta.sc");

const M: u64 = u64.max_value();
const Q: u64 = M / 2;
const R: u64 = M % 3;
const LT: bool = M < (0 as u64);
const GT: bool = M > (0 as u64);
const NE: bool = M != u64.max_value();

// 2^63 / (2^64-1): the divide that used to be signed INT64_MIN / -1.
const H: u64 = (1 as u64) << 63;
const X: u64 = H / M;
// An unsigned right shift is logical.
const SHR: u64 = H >> 63;
// Unary minus wraps in the operand's own width (`-x` on an unsigned operand is
// E300, so the unsigned case is written as a subtraction).
const NEGI: i8 = -(i8.min_value());
const NEG: u64 = (0 as u64) - (1 as u64);

const IMIN: i8 = i8.min_value() / (-1 as i8);
const IMINR: i8 = i8.min_value() % (-1 as i8);
const I32D: i32 = i32.min_value() / (-1 as i32);
const I8L: i8 = (-128 as i8) >> 7;
const U8M: u8 = (200 as u8) * (2 as u8);
const CAST: u64 = ((0 as i64) - (1 as i64)) as u64;

m.assert(Q + (1 as u64) == (1 as u64) << 63, "u64.max_value() / 2 is 2^63-1");
m.assert(Q * (2 as u64) == M - (1 as u64), "u64.max_value() / 2 doubled");
m.assert(R == 0, "u64.max_value() % 3");
m.assert(!LT, "u64.max_value() < 0 is false");
m.assert(GT, "u64.max_value() > 0 is true");
m.assert(!NE, "u64.max_value() != u64.max_value() is false");
m.assert(X == 0, "2^63 / (2^64-1)");
m.assert(SHR == 1, "2^63 >> 63 is 1");
m.assert(NEG == u64.max_value(), "(0 as u64) - 1 wraps");
m.assert(NEGI == -128, "-i8.min_value() wraps");
m.assert(IMIN == -128, "i8.min_value() / -1 wraps to i8.min_value()");
m.assert(IMINR == 0, "i8.min_value() % -1");
m.assert(I32D == -2147483648, "i32.min_value() / -1 wraps");
m.assert(I8L == -1, "an arithmetic right shift keeps the sign");
m.assert(U8M == 144, "u8 multiply wraps");
m.assert(CAST == u64.max_value(), "(-1 as i64) as u64 sign-extends");

fn main() -> i32 {
    return 0;
}
