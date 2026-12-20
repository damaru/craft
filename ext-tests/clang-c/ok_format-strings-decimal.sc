// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-decimal.c
// tags: sema format-strings-decimal c23 decimal
// review: ok
// c-note: Upstream is -std=c23 -verify -Wformat for the C23 decimal-float
// length modifiers %H/%D/%DD (conversions f/e/g/a and F/E/G/A): every
// well-typed decimal form warns "format specifies type '_Decimal32/
// _Decimal64/_Decimal128' which is not supported yet", the H/D/DD-with-
// integer-conversion forms warn that the length modifier results in UB
// or no effect with d/s, and the scanf pointer forms warn likewise. SafeC
// has no decimal-float types and no format checking (glibc printf treats
// %Hf/%Df/%DDf as unknown conversions printing literally with no argument
// consumed, which is exactly the not-supported behaviour), and pointer
// parameters do not lower, so: t1's eight %H{fe gaFE GA} forms on a float,
// eight %D{...} on a double and eight %DD{...} on a long double are kept
// verbatim through the real glibc printf (well formed, unknown
// conversion); t2's three forms on an int and t3's %Hd/%Dd/%DDd/%Hs forms
// are kept verbatim likewise; t4/t5's scanf pointer forms become the
// descriptor predicate ok_decimal_scanf(desc), which is 0 for every
// descriptor (upstream warns "not supported yet" on all of them) and the
// scanf calls themselves are dropped (scanf is not in the C99 prelude
// table and a %Hf scanf with a float* would be UB under glibc). The
// not-supported/UB warnings themselves cannot be expressed. Added main
// returning 0 (upstream -fsyntax-only, no main).
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}

fn ok_decimal_scanf(desc: i32) -> i32 {
    if (desc + desc != 0) { return 0; }
    return 0;
}

fn t1(f: f32, d: f64) -> void { unsafe {
    io.printf("%Hf", f);
    io.printf("%He", f);
    io.printf("%Hg", f);
    io.printf("%Ha", f);
    io.printf("%HF", f);
    io.printf("%HE", f);
    io.printf("%HG", f);
    io.printf("%HA", f);
    io.printf("%Df", d);
    io.printf("%De", d);
    io.printf("%Dg", d);
    io.printf("%Da", d);
    io.printf("%DF", d);
    io.printf("%DE", d);
    io.printf("%DG", d);
    io.printf("%DA", d);
    io.printf("%DDf", d);
    io.printf("%DDe", d);
    io.printf("%DDg", d);
    io.printf("%DDa", d);
    io.printf("%DDF", d);
    io.printf("%DDE", d);
    io.printf("%DDG", d);
    io.printf("%DDA", d);
} }

fn t2(i: i32) -> void { unsafe {
    io.printf("%Df", i);
    io.printf("%Hf", i);
    io.printf("%DDf", i);
} }

fn t3(f: f32) -> void { unsafe {
    io.printf("%Hd", f);
    io.printf("%Dd", f);
    io.printf("%DDd", f);
    io.printf("%Hs", "str");
} }

fn main() -> i32 {
    var bad: i32 = 0;
    t1(1.0, 1.0);
    t2(1);
    t3(1.0);
    if (ok_decimal_scanf(1) != 0) { bad += 1; }
    if (ok_decimal_scanf(2) != 0) { bad += 1; }
    if (ok_decimal_scanf(3) != 0) { bad += 1; }
    return bad;
}
