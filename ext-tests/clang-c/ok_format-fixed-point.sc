// source: refs/rust/src/llvm-project/clang/test/Sema/format-fixed-point.c
// tags: sema format-fixed-point fixed-point
// review: fixed replaced the invented descriptor arithmetic with the source's own declarations and the 75 printf calls (into a stub)
// c-note: upstream is a -verify matrix over ISO/IEC TR 18037 fixed-point
// types (_Fract/_Accum, signed and unsigned, plain and _Sat) against the
// %r/%R/%k/%K conversions, run twice (-ffixed-point, and WITHOUT_FIXED_POINT
// where the conversions are invalid for plain int). SafeC has neither
// fixed-point types nor _Sat, so the 24 fixed-point objects are plain i32
// (their values are never observed: the test only produces diagnostics) and
// the plain-integer objects keep their C types. The calls are kept verbatim
// as `p(fmt, arg)` into a local stub, because glibc printf would treat
// %r/%R/%k/%K as unknown conversions and consume arguments unpredictably;
// every call site, format string and argument is the upstream one (10 + 24 +
// 41 calls), so the structure of the matrix survives. The warnings
// themselves have no SafeC counterpart. The WITHOUT_FIXED_POINT branch is the
// degenerate case of the same predicate and is dropped. `fl` and `d` stay
// `var` because a const float item is E603 (ISS-184), so their two reads sit
// in a statement-form unsafe block. main is added
// (upstream is -fsyntax-only, no main).
fn p(fmt: str, x: i32) -> void { if (fmt.len as i32 + x == -2147483647) { } }

const s: c_short = 0;
const us: c_ushort = 0;
const i: i32 = 0;
const ui: c_uint = 0;
const l: c_long = 0;
const ul: c_ulong = 0;
var fl: f32 = 0.0;
var d: f64 = 0.0;
const c: c_char = 0;
const uc: c_uchar = 0;

// fixed-point objects: SafeC has no _Fract/_Accum/_Sat type, i32 stands in.
const sf: i32 = 0;
const f: i32 = 0;
const lf: i32 = 0;
const usf: i32 = 0;
const uf: i32 = 0;
const ulf: i32 = 0;
const sa: i32 = 0;
const a: i32 = 0;
const la: i32 = 0;
const usa: i32 = 0;
const ua: i32 = 0;
const ula: i32 = 0;
const sat_sf: i32 = 0;
const sat_f: i32 = 0;
const sat_lf: i32 = 0;
const sat_usf: i32 = 0;
const sat_uf: i32 = 0;
const sat_ulf: i32 = 0;
const sat_sa: i32 = 0;
const sat_a: i32 = 0;
const sat_la: i32 = 0;
const sat_usa: i32 = 0;
const sat_ua: i32 = 0;
const sat_ula: i32 = 0;

fn test_invalid_args() -> void {
    // fl/d stay `var` (a const float item is E603, ISS-184), so these reads
    // are inside a statement-form unsafe block.
    unsafe {
    p("%r", s as i32);
    p("%r", us as i32);
    p("%r", i as i32);
    p("%r", ui as i32);
    p("%r", l as i32);
    p("%r", ul as i32);
    p("%r", fl as i32);
    p("%r", d as i32);
    p("%r", c as i32);
    p("%r", uc as i32);
    }
}

fn test_fixed_point_specifiers() -> void {
    p("%r", f as i32);
    p("%R", uf as i32);
    p("%k", a as i32);
    p("%K", ua as i32);
    p("%r", sf as i32);
    p("%r", lf as i32);
    p("%R", usf as i32);
    p("%R", ulf as i32);
    p("%k", sa as i32);
    p("%k", la as i32);
    p("%K", usa as i32);
    p("%K", ula as i32);
    p("%r", uf as i32);
    p("%R", f as i32);
    p("%k", ua as i32);
    p("%K", a as i32);
    p("%r", a as i32);
    p("%R", ua as i32);
    p("%k", f as i32);
    p("%K", uf as i32);
    p("%r", sat_f as i32);
    p("%R", sat_uf as i32);
    p("%k", sat_a as i32);
    p("%K", sat_ua as i32);
}

fn test_length_modifiers_and_flags() -> void {
    p("%hr", sf as i32);
    p("%lr", lf as i32);
    p("%hR", usf as i32);
    p("%lR", ulf as i32);
    p("%hk", sa as i32);
    p("%lk", la as i32);
    p("%hK", usa as i32);
    p("%lK", ula as i32);
    p("%hr", sat_sf as i32);
    p("%lr", sat_lf as i32);
    p("%hR", sat_usf as i32);
    p("%lR", sat_ulf as i32);
    p("%hk", sat_sa as i32);
    p("%lk", sat_la as i32);
    p("%hK", sat_usa as i32);
    p("%lK", sat_ula as i32);
    p("%10r", f as i32);
    p("%10.10r", f as i32);
    p("%010r", f as i32);
    p("%-10r", f as i32);
    p("%.10r", f as i32);
    p("%+r", f as i32);
    p("% r", f as i32);
    p("%#r", f as i32);
    p("%#.r", f as i32);
    p("%#.0r", f as i32);
    p("%zr", f as i32);
    p("%llr", f as i32);
    p("%hhr", f as i32);
    p("%+hR", usf as i32);
    p("%+R", uf as i32);
    p("%+lR", ulf as i32);
    p("%+hK", usa as i32);
    p("%+K", ua as i32);
    p("%+lK", ula as i32);
    p("% hR", usf as i32);
    p("% R", uf as i32);
    p("% lR", ulf as i32);
    p("% hK", usa as i32);
    p("% K", ua as i32);
    p("% lK", ula as i32);
}

fn main() -> i32 {
    test_invalid_args();
    test_fixed_point_specifiers();
    test_length_modifiers_and_flags();
    return 0;
}
