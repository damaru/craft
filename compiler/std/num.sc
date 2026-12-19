// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially float decimal parsing
// Eisel-Lemire rounding and edge cases), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/num.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - parse_u64_radix / parse_i64_radix: requires(2 <= radix && radix <= 36);
//     loop decreases(s.len - i); exact overflow boundary check (max / radix).
//   - Note per spec/rules.md §C.5: parse_f64, parse_f32, try_float_to_int,
//     sat_float_to_int touch floats and are discharged by test, not by proof.
// ============================================================================

use error = include(std/error.sc);

pub enum ParseErrKind {
    Empty,
    InvalidDigit,
    Overflow,
    Underflow,
    InvalidFloat,
}

pub struct ParseErr {
    pub kind: ParseErrKind,
    pub at: usize,
}

pub fn ParseErr.message(a: lifetime, self: ref(a, ParseErr)) -> str(a) {
    match self.kind {
        ParseErrKind.Empty        => { return "empty numeric string"; }
        ParseErrKind.InvalidDigit => { return "invalid digit"; }
        ParseErrKind.Overflow     => { return "numeric overflow"; }
        ParseErrKind.Underflow    => { return "numeric underflow"; }
        ParseErrKind.InvalidFloat => { return "invalid floating-point literal"; }
    }
}

satisfy error.Error(ParseErr) {
    const message = ParseErr.message;
}

fn digit_val(c: u8) -> i32 {
    if c >= 48 && c <= 57 { return (c - 48) as i32; }
    if c >= 97 && c <= 122 { return ((c - 97) + 10) as i32; }
    if c >= 65 && c <= 90 { return ((c - 65) + 10) as i32; }
    return -1;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(2 <= radix && radix <= 36)
//   loop decreases(s.len - i)
pub fn parse_u64_radix(s: str, radix: u32) -> Result(u64, ParseErr) {
    if radix < 2 || radix > 36 {
        trap("num.parse_u64_radix: radix must be in 2..=36");
    }
    if s.len == 0 {
        return Err(ParseErr { kind: ParseErrKind.Empty, at: 0 });
    }
    var i: usize = 0;
    if s[0] == 43 { // '+'
        i = 1;
        if i == s.len {
            return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: 0 });
        }
    }
    const r64: u64 = radix as u64;
    const max_u64: u64 = 0xffffffffffffffff;
    const lim: u64 = max_u64 / r64;
    var acc: u64 = 0;
    while i < s.len {
        const d: i32 = digit_val(s[i]);
        if d < 0 || (d as u32) >= radix {
            return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: i });
        }
        const du: u64 = d as u64;
        if acc > lim {
            return Err(ParseErr { kind: ParseErrKind.Overflow, at: i });
        }
        const mul: u64 = acc * r64;
        if max_u64 - mul < du {
            return Err(ParseErr { kind: ParseErrKind.Overflow, at: i });
        }
        acc = mul + du;
        i = i + 1;
    }
    return Ok(acc);
}

// TODO(M7-RULES): Revisit in M7:
//   requires(2 <= radix && radix <= 36)
//   loop decreases(s.len - i)
pub fn parse_i64_radix(s: str, radix: u32) -> Result(i64, ParseErr) {
    if radix < 2 || radix > 36 {
        trap("num.parse_i64_radix: radix must be in 2..=36");
    }
    if s.len == 0 {
        return Err(ParseErr { kind: ParseErrKind.Empty, at: 0 });
    }
    var neg: bool = false;
    var i: usize = 0;
    if s[0] == 45 { // '-'
        neg = true;
        i = 1;
    } else if s[0] == 43 { // '+'
        i = 1;
    }
    if i == s.len {
        return Err(ParseErr { kind: ParseErrKind.InvalidDigit, at: 0 });
    }
    match parse_u64_radix(s[i..s.len], radix) {
        Err(e) => {
            if neg {
                match e.kind {
                    ParseErrKind.Overflow => { return Err(ParseErr { kind: ParseErrKind.Underflow, at: e.at + i }); }
                    default => { return Err(ParseErr { kind: e.kind, at: e.at + i }); }
                }
            }
            return Err(ParseErr { kind: e.kind, at: e.at + i });
        }
        Ok(mag) => {
            const max_pos: u64 = 0x7fffffffffffffff;
            const max_neg: u64 = 0x8000000000000000;
            if neg {
                if mag > max_neg {
                    return Err(ParseErr { kind: ParseErrKind.Underflow, at: s.len - 1 });
                }
                return Ok(((0 as u64) - mag) as i64);
            }
            if mag > max_pos {
                return Err(ParseErr { kind: ParseErrKind.Overflow, at: s.len - 1 });
            }
            return Ok(mag as i64);
        }
    }
}

pub fn parse_u64(s: str) -> Result(u64, ParseErr) { return parse_u64_radix(s, 10); }
pub fn parse_i64(s: str) -> Result(i64, ParseErr) { return parse_i64_radix(s, 10); }

pub fn parse_u32(s: str) -> Result(u32, ParseErr) {
    match parse_u64_radix(s, 10) {
        Err(e) => { return Err(e); }
        Ok(v) => {
            const max_u32: u64 = 0xffffffff;
            if v > max_u32 {
                return Err(ParseErr { kind: ParseErrKind.Overflow, at: s.len - 1 });
            }
            return Ok(v as u32);
        }
    }
}

pub fn parse_i32(s: str) -> Result(i32, ParseErr) {
    match parse_i64_radix(s, 10) {
        Err(e) => { return Err(e); }
        Ok(v) => {
            if v > 2147483647 {
                return Err(ParseErr { kind: ParseErrKind.Overflow, at: s.len - 1 });
            }
            if v < -2147483648 {
                return Err(ParseErr { kind: ParseErrKind.Underflow, at: s.len - 1 });
            }
            return Ok(v as i32);
        }
    }
}

pub fn parse_usize(s: str) -> Result(usize, ParseErr) {
    match parse_u64_radix(s, 10) {
        Err(e) => { return Err(e); }
        Ok(v) => { return Ok(v as usize); }
    }
}

// Draft locale-free decimal f64 parser (upgrade to Eisel-Lemire / exact big-int on M6 review)
pub fn parse_f64(s: str) -> Result(f64, ParseErr) {
    if s.len == 0 {
        return Err(ParseErr { kind: ParseErrKind.Empty, at: 0 });
    }
    var i: usize = 0;
    var neg: bool = false;
    if s[i] == 45 { neg = true; i = i + 1; }
    else if s[i] == 43 { i = i + 1; }
    if i == s.len {
        return Err(ParseErr { kind: ParseErrKind.InvalidFloat, at: 0 });
    }
    var val: f64 = 0.0;
    var any_digit: bool = false;
    while i < s.len && s[i] >= 48 && s[i] <= 57 {
        val = val * 10.0 + ((s[i] - 48) as f64);
        any_digit = true;
        i = i + 1;
    }
    if i < s.len && s[i] == 46 { // '.'
        i = i + 1;
        var scale: f64 = 0.1;
        while i < s.len && s[i] >= 48 && s[i] <= 57 {
            val = val + ((s[i] - 48) as f64) * scale;
            scale = scale * 0.1;
            any_digit = true;
            i = i + 1;
        }
    }
    if !any_digit {
        return Err(ParseErr { kind: ParseErrKind.InvalidFloat, at: i });
    }
    if i < s.len && (s[i] == 101 || s[i] == 69) { // 'e' or 'E'
        i = i + 1;
        var exp_neg: bool = false;
        if i < s.len && s[i] == 45 { exp_neg = true; i = i + 1; }
        else if i < s.len && s[i] == 43 { i = i + 1; }
        var exp: i32 = 0;
        var exp_digits: bool = false;
        while i < s.len && s[i] >= 48 && s[i] <= 57 {
            if exp < 10000 { exp = exp * 10 + ((s[i] - 48) as i32); }
            exp_digits = true;
            i = i + 1;
        }
        if !exp_digits {
            return Err(ParseErr { kind: ParseErrKind.InvalidFloat, at: i });
        }
        var k: i32 = 0;
        while k < exp {
            if exp_neg { val = val * 0.1; } else { val = val * 10.0; }
            k = k + 1;
        }
    }
    if i != s.len {
        return Err(ParseErr { kind: ParseErrKind.InvalidFloat, at: i });
    }
    if neg { val = -val; }
    return Ok(val);
}

pub fn parse_f32(s: str) -> Result(f32, ParseErr) {
    match parse_f64(s) {
        Err(e) => { return Err(e); }
        Ok(v) => { return Ok(v as f32); }
    }
}

pub fn try_f64_to_i64(x: f64) -> Option(i64) {
    if x != x { return None; }
    if x < -9223372036854775808.0 || x >= 9223372036854775808.0 { return None; }
    return Some(x as i64);
}

pub fn sat_f64_to_i64(x: f64) -> i64 {
    if x != x { return 0; }
    const max_i64: i64 = 9223372036854775807;
    if x <= -9223372036854775808.0 { return (-max_i64) - 1; }
    if x >= 9223372036854775808.0 { return max_i64; }
    return x as i64;
}
