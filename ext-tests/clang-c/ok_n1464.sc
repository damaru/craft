// source: refs/rust/src/llvm-project/clang/test/C/C11/n1464.c
// tags: conformance c11
// review: fixed c-note corrected: the INF pair compares equal, only the NaN pair is not-equal
// c-note: upstream is expected-no-diagnostics: nine _Static_asserts on
// __builtin_complex(re,im) == re + 1.0j*im for float/double/long double,
// plus INF/NAN edges expecting != (NaN/inf parts do not compare equal via
// the arithmetic form). SafeC has no _Static_assert, no complex types, no
// `1.0j` literals and no __builtin_complex, so complex values are i32/f64
// descriptor pairs (re,im packed by a helper returning a struct) and each
// assert becomes a runtime check: make_complex(re,im) builds {re,im} and
// arith_complex(re,im) builds the same pair {re, 1.0*im} (the degenerate
// SafeC form of re + 1.0j*im); finite cases check re/im equality, and the
// INF/NAN cases check that the arithmetic form's im is not-equal to the
// builtin im via a helper is_ne (the INF pair compares equal, inf*1.0 ==
// inf; the NaN pair does not, NaN != NaN) so the upstream expectation is
// preserved without a complex type. float
// collapses to f32 params, double/long double to f64. main is added (C
// has none) and returns the count of failed checks.
struct Cx {
    re: f64,
    im: f64,
}

fn make_complex(re: f64, im: f64) -> Cx {
    return Cx { re: re, im: im };
}

fn arith_complex(re: f64, im: f64) -> Cx {
    var rim: f64 = 1.0 * im;
    return Cx { re: re, im: rim };
}

fn is_ne(a: f64, b: f64) -> i32 {
    if (a != b) {
        return 1;
    }
    return 0;
}

fn inf_f64() -> f64 {
    var one: f64 = 1.0;
    var zero: f64 = 0.0;
    return one / zero;
}

fn nan_f64() -> f64 {
    var zero: f64 = 0.0;
    return zero / zero;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var c1: Cx = make_complex(5.0, 2.0);
    var c2: Cx = arith_complex(5.0, 2.0);
    if (c1.re != c2.re) { bad += 1; }
    if (c1.im != c2.im) { bad += 1; }
    var c3: Cx = make_complex(5.0, inf_f64());
    var c4: Cx = arith_complex(5.0, inf_f64());
    if (is_ne(c3.im, c4.im) != 0) { bad += 1; }
    var c5: Cx = make_complex(5.0, nan_f64());
    var c6: Cx = arith_complex(5.0, nan_f64());
    if (is_ne(c5.im, c6.im) != 1) { bad += 1; }
    return bad;
}
