// source: refs/rust/src/llvm-project/clang/test/C/C99/n696.c
// tags: conformance c99
// review: ok
// c-note: upstream is -verify for WG14 N696 (also N631, standard
// pragmas became pragmas rather than macros): `#pragma STDC
// FENV_ACCESS ON`, `CX_LIMITED_RANGE ON` and `FP_CONTRACT ON` are
// accepted because macros are not expanded in _Pragma, so ON stays
// the token ON instead of expanding to 12; with BLERP (macro-defined
// as OFF) the same three pragmas are expected warnings because
// BLERP is not ON/OFF/DEFAULT and the macro expansion to OFF does
// not apply inside a pragma. SafeC has no preprocessor and no
// `#pragma STDC`, so the pragmas are dropped and the two defines
// become item-level consts keeping their shape: on696 is the ON
// sites' macro value 12, blerp696 is 0 as the sentinel for the
// non-ON/OFF/DEFAULT token (its expansion to OFF is exactly what
// upstream diagnoses, so that part is dropped, not translated).
// fn main() -> i32 is added (upstream C has none) and checks both
// consts.
const on696: i32 = 12;
const blerp696: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (on696 != 12) { bad += 1; }
    if (blerp696 != 0) { bad += 1; }
    return bad;
}
