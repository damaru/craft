// source: refs/rust/src/llvm-project/clang/test/C/C11/n1514.c
// tags: conformance c11
// review: fixed the garbled c-note text (st..._complex_defined) now names stdc_iec_559_complex_defined
// c-note: upstream is expected-no-diagnostics: #error if __STDC_IEC_559_COMPLEX__
// (Annex G imaginary support) is defined. SafeC has no preprocessor, no
// feature-test macros and no complex/imaginary types, so absence is modelled
// by a const stdc_iec_559_complex_defined = 0 and main (added; upstream C has
// none)
// checks it is 0, preserving the upstream assertion form-for-form as an
// integer. No complex value is constructed.
const stdc_iec_559_complex_defined: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    if (stdc_iec_559_complex_defined != 0) { bad += 1; }
    return bad;
}
