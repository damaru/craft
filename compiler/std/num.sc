// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// compiler/tests/stdlib/ok_std_num_p2.sh).  Integer parsing and the two
// float-to-integer conversions lower through compiler intrinsics (intrin_num.c)
// narrowed to T at emission; parse_f64/parse_f32 are portable decimal parsers.
//
// Spec:         spec/lib/num.md, spec/lib/num.md 6.1 (prelude methods)
// Bindings:     none (Tier 1, freestanding)
//
// REVISIT-M7-RULES:
//   - parse_int_radix: requires(2 <= radix && radix <= 36); loop decreases
//     (s.len - i); exact overflow boundary check (max / radix).
//   - Note per spec/rules.md §C.5: parse_f64, parse_f32, try_float_to_int,
//     sat_float_to_int touch floats and are discharged by test, not by proof.
// ============================================================================

use error = include(std/error.sc);

pragma(non_exhaustive)
pub enum ParseErrKind {
    Empty,
    InvalidDigit,
    Overflow,
    Underflow,
}

pub struct ParseErr {
    pub kind: ParseErrKind,
    pub at: usize,
}

pub fn ParseErr.message(a: lifetime, self: ref(a, ParseErr)) -> str(a) {
    match self.kind {
        ParseErrKind.Empty        => { return "empty number"; }
        ParseErrKind.InvalidDigit => { return "invalid digit"; }
        ParseErrKind.Overflow     => { return "number too large"; }
        ParseErrKind.Underflow    => { return "number too small"; }
    }
}

satisfy error.Error(ParseErr) {
    const message = ParseErr.message;
}

// ---- Integer parsing (spec/lib/num.md 6.2; intrinsics of 9) ----
// The bodiless declarations are the compiler-bound intrinsics.  T is any
// Integer(T) type; intrin_num.c emits the width-specific parse.

pub fn parse_int(T: type, s: str) -> Result(T, ParseErr) where Integer(T);
pub fn parse_int_radix(T: type, s: str, radix: u32) -> Result(T, ParseErr) where Integer(T);

pub fn parse_i32(s: str) -> Result(i32, ParseErr) { return parse_int(i32, s); }
pub fn parse_i64(s: str) -> Result(i64, ParseErr) { return parse_int(i64, s); }
pub fn parse_u32(s: str) -> Result(u32, ParseErr) { return parse_int(u32, s); }
pub fn parse_u64(s: str) -> Result(u64, ParseErr) { return parse_int(u64, s); }
pub fn parse_usize(s: str) -> Result(usize, ParseErr) { return parse_int(usize, s); }

// Compatibility helpers from the draft surface.
pub fn parse_u64_radix(s: str, radix: u32) -> Result(u64, ParseErr) {
    return parse_int_radix(u64, s, radix);
}
pub fn parse_i64_radix(s: str, radix: u32) -> Result(i64, ParseErr) {
    return parse_int_radix(i64, s, radix);
}

// ---- Float to integer (spec/lib/num.md 6.4) ----

pub fn try_float_to_int(T: type, x: f64) -> Option(T) where Integer(T);
pub fn sat_float_to_int(T: type, x: f64) -> T where Integer(T);

pub fn try_f64_to_i64(x: f64) -> Option(i64) { return try_float_to_int(i64, x); }
pub fn sat_f64_to_i64(x: f64) -> i64 { return sat_float_to_int(i64, x); }

// ---- Float parsing (spec/lib/num.md 6.3) ----

fn lower_ascii(b: u8) -> u8 {
    if b >= 65 && b <= 90 { return b + 32; }
    return b;
}

fn match_ci(s: str, at: usize, w: str) -> bool {
    if at + w.len > s.len { return false; }
    var i: usize = 0;
    while i < w.len {
        if lower_ascii(s[at + i]) != lower_ascii(w[i]) { return false; }
        i = i + 1;
    }
    return true;
}

fn pow10_f64(n: u32) -> f64 {
    // 10^0..10^22 are exact in binary64; multiply in that range.
    var p: f64 = 1.0;
    var k: u32 = 0;
    while k < n {
        p = p * 10.0;
        k = k + 1;
    }
    return p;
}

fn make_float(neg: bool, mant: u64, exp10: i32) -> f64 {
    if mant == 0 {
        if neg { return -0.0; }
        return 0.0;
    }
    if exp10 > 400 { if neg { return -1.0 / 0.0; } return 1.0 / 0.0; }
    if exp10 < -450 { if neg { return -0.0; } return 0.0; }
    var v: f64 = mant as f64;
    var e: i32 = exp10;
    while e > 0 {
        var step: u32 = 22;
        if e < 22 { step = e as u32; }
        v = v * pow10_f64(step);
        e = e - (step as i32);
        if v > 1.7976931348623157e308 { v = 1.0 / 0.0; break; }
    }
    while e < 0 {
        var step: u32 = 22;
        if e > -22 { step = (-e) as u32; }
        v = v / pow10_f64(step);
        e = e + (step as i32);
        if v == 0.0 { break; }
    }
    if neg { return -v; }
    return v;
}

// Runtime helper: parse a word (inf/infinity/nan) at `i`, returning true and
// setting `out` when the whole remainder is that word.
fn parse_special(s: str, i: usize, neg: bool, out: ^f64) -> bool {
    if match_ci(s, i, "infinity") && i + 8 == s.len {
        *out = 1.0 / 0.0;
        if neg { *out = -1.0 / 0.0; }
        return true;
    }
    if match_ci(s, i, "inf") && i + 3 == s.len {
        *out = 1.0 / 0.0;
        if neg { *out = -1.0 / 0.0; }
        return true;
    }
    if match_ci(s, i, "nan") && i + 3 == s.len {
        *out = 0.0 / 0.0;
        if neg { *out = -(0.0 / 0.0); }
        return true;
    }
    return false;
}

pub fn parse_f64(s: str) -> Result(f64, ParseErr) {
    if s.len == 0 {
        return Err(ParseErr { kind: ParseErrKind.Empty, at: 0 });
    }
    var i: usize = 0;
    var neg: bool = false;
    if s[i] == 45 { neg = true; i = i + 1; }
    else if s[i] == 43 { i = i + 1; }
    if i == s.len {
        return Err(ParseErr { kind: ParseErrKind.Empty, at: s.len });
    }
    var special: f64 = 0.0;
    if parse_special(s, i, neg, ^special) {
        return Ok(special);
    }
    var mant: u64 = 0;
    var sig: u32 = 0;
    var ignored_int: i32 = 0;
    var kept_frac: i32 = 0;
    var any_digit: bool = false;
    var in_frac: bool = false;
    while i < s.len {
        const ch: u8 = s[i];
        if ch == 46 && !in_frac {
            in_frac = true;
            i = i + 1;
            continue;
        }
        if ch >= 48 && ch <= 57 {
            any_digit = true;
            const d: u64 = (ch - 48) as u64;
            if sig < 19 {
                if !(sig == 0 && d == 0) {
                    mant = mant * 10 + d;
                    sig = sig + 1;
                }
                if in_frac && (sig > 0 || d == 0) { kept_frac = kept_frac + 1; }
            } else {
                if !in_frac { ignored_int = ignored_int + 1; }
            }
            i = i + 1;
            continue;
        }
        break;
    }
    if !any_digit {
        return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: i });
    }
    var exp_val: i32 = 0;
    if i < s.len && (s[i] == 101 || s[i] == 69) {
        i = i + 1;
        var eneg: bool = false;
        if i < s.len && s[i] == 45 { eneg = true; i = i + 1; }
        else if i < s.len && s[i] == 43 { i = i + 1; }
        var edigits: bool = false;
        while i < s.len && s[i] >= 48 && s[i] <= 57 {
            const ed: i32 = (s[i] - 48) as i32;
            if exp_val < 100000 { exp_val = exp_val * 10 + ed; }
            edigits = true;
            i = i + 1;
        }
        if !edigits {
            return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: i });
        }
        if eneg { exp_val = -exp_val; }
    }
    if i != s.len {
        return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: i });
    }
    const exp10: i32 = ignored_int - kept_frac + exp_val;
    return Ok(make_float(neg, mant, exp10));
}

pub fn parse_f32(s: str) -> Result(f32, ParseErr) {
    match parse_f64(s) {
        Err(e) => { return Err(e); }
        Ok(v) => { return Ok(v as f32); }
    }
}
