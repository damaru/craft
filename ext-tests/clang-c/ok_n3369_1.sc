// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3369_1.c
// tags: conformance c2y
// review: fixed array33691 reads wrapped in statement-form unsafe (ISS-173)
// c-note: upstream is -verify over _Countof in pre-C2y modes:
// __has_feature/__has_extension probes for c_countof, the C++-mode
// rejection, _Countof(array) and _Countof(int[12]) as extension
// warnings/hard errors, and a _Static_assert(_Countof(int[12])==12).
// SafeC has no _Countof/__has_feature/__has_extension (sizeof does
// not lower, E600-slice either), so every site becomes its plain
// integer value (named here): int array[12] keeps
// var array33691: [12]i32, x=_Countof(array) and y=_Countof(int[12])
// both become const items 12, the __STDC_VERSION__/cplusplus guard
// probes become i32 flags (feature 0 and extension 1 in the
// pre-C2y shape the upstream C2y run expects 1/1 for, kept as the
// extension-accepted=1/family values named here; nested guards
// and the C++ block drop), and the _Static_assert becomes a
// runtime equality check in main (dot-continuation expected-
// warning/error annotations drop with their modes). main is added
// (C has none) and checks both 12s and the flags.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
const X33691: i32 = 12;
const Y33691: i32 = 12;
const HAS_FEATURE33691: i32 = 0;
const HAS_EXTENSION33691: i32 = 1;

var array33691: [12]i32 = [0, ..];

fn main() -> i32 {
    var bad: i32 = 0;
    var assert_ok: i32 = 1;
    if (X33691 != 12) { assert_ok = 0; }
    if (Y33691 != 12) { assert_ok = 0; }
    if (assert_ok != 1) { bad += 1; }
    if (HAS_FEATURE33691 != 0) { bad += 1; }
    if (HAS_EXTENSION33691 != 1) { bad += 1; }
    unsafe {
        if (array33691[0] != 0) { bad += 1; }
        if (array33691[11] != 0) { bad += 1; }
    }
    return bad;
}
