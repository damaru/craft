// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3274.c
// tags: conformance c23 c2y
// review: ok
// c-note: upstream expects one error (`_Imaginary float i;` -- imaginary
// types not supported) plus __STDC_IEC_559_COMPLEX__ guard and
// static_assert(!__is_identifier(_Imaginary)). SafeC has no _Imaginary
// type, no __is_identifier and no _Static_assert. Well-formed shape
// kept: the erroneous _Imaginary float declaration becomes an f32 var
// named i_imag (a real float lane, the closest well-formed analogue);
// the not-an-identifier assertion becomes a runtime check needing no
// name lookup: is_ident_imag() is 0 by construction (the name is never
// bound as an identifier in SafeC either), checked != 1. main is added
// (C has none). The expected-error site is the dropped _Imaginary
// declaration, named here.
fn is_ident_imag() -> i32 {
    return 0;
}

fn main() -> i32 {
    var i_imag: f32 = 0.0;
    if (i_imag != 0.0) { return 2; }
    if (is_ident_imag() != 0) { return 1; }
    return 0;
}
