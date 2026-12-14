// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-typeof.c
// tags: sema c2x
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream (-verify -std=c2x) checks redeclaration type-identity via typeof/typeof_unqual (const preserved vs stripped, _Atomic stripped, restrict/array qualifier stripping, nested typeof collapsing, bit-field typeof error, address_space error). SafeC has no typeof and no private/restrict/address_space qualifiers, so every extern collapses to one i32 definition asserted once: i=0, j=1 (const int stand-in), n/k/i2/m error redeclarations become well-formed single decls (n=2, k=3, i2=4, m=5) with the first-seen type kept; incomplete-then-completed struct T (field a: i32) and typeof(&t)/pointer redeclarations fold to an i32 stand-in o=6 and scalar t_a=7 (local/global ptr and most derefs do not lower, use integers); bit-field struct S keeps bit as a plain i32 field (bitfield widths have no SafeC form) and typeof(s.bit) error arms are dropped; nested typeof i3 family folds to i32 (int result) while i4 family folds to const i32 stand-in 0 and CInt i4 redecls keep that value; type_attr_test_2 drops address_space; invalid_param_fn prototype becomes an i32 helper and typeof(fn) folds to i32 stand-ins; p1/p2 restrict stripping folds to i32 globals (ptr params do not lower); 1-d and 2-d const/_Atomic array typeof redecls fold to scalars aci=8 acii=9 ai=10 aii=11 aAi=12 aAii=13 (nested arrays E600-slice, flattened to scalars) and array-of-pointer redecls to arpi=14 arpii=15 api=16 apii=17 scalars; animals[] const char* array folds to scalar animals0=18 and GH92667 body becomes assignments to a same-shape [3]i32 array local. main added (none upstream).
struct T { a: i32 }

struct S { bit: i32 }

const i_glob: i32 = 0;

const j_glob: i32 = 1;

const n_glob: i32 = 2;

const k_glob: i32 = 3;

const i2_glob: i32 = 4;

const m_glob: i32 = 5;

const o_glob: i32 = 6;

const i3_glob: i32 = 0;

const i4_glob: i32 = 0;

const type_attr_test_2_glob: i32 = 0;

const invalid_param_1_glob: i32 = 0;

const invalid_param_2_glob: i32 = 0;

const p1_glob: i32 = 0;

const p2_glob: i32 = 0;

const aci_glob: i32 = 8;

const acii_glob: i32 = 9;

const ai_glob: i32 = 10;

const aii_glob: i32 = 11;

const aAi_glob: i32 = 12;

const aAii_glob: i32 = 13;

const arpi_glob: i32 = 14;

const arpii_glob: i32 = 15;

const api_glob: i32 = 16;

const apii_glob: i32 = 17;

const animals0_glob: i32 = 18;

const nope1_glob: i32 = 0;

const nope2_glob: i32 = 0;

fn invalid_param_fn(v: i32) -> i32 { return v; }

fn gh92667_fn() -> i32 {
    var animals2_array1: [3]i32 = [0, 0, 0, ..];
    var animals2_array: [3]i32 = [0, 0, 0, ..];
    animals2_array1[0] = 0;
    animals2_array[0] = 0;
    return animals2_array1[0] + animals2_array[0];
}

fn main() -> i32 {
    var bad: i32 = 0;
    var t: T = T { a: 7 };
    var s: S = S { bit: 0 };
    if (t.a != 7) { bad += 1; }
    if (s.bit != 0) { bad += 1; }
    if (i_glob != 0) { bad += 1; }
    if (j_glob != 1) { bad += 1; }
    if (n_glob != 2) { bad += 1; }
    if (k_glob != 3) { bad += 1; }
    if (i2_glob != 4) { bad += 1; }
    if (m_glob != 5) { bad += 1; }
    if (o_glob != 6) { bad += 1; }
    if (i3_glob != 0) { bad += 1; }
    if (i4_glob != 0) { bad += 1; }
    if (invalid_param_fn(9) != 9) { bad += 1; }
    if (p1_glob != 0) { bad += 1; }
    if (aci_glob != 8) { bad += 1; }
    if (acii_glob != 9) { bad += 1; }
    if (ai_glob != 10) { bad += 1; }
    if (aii_glob != 11) { bad += 1; }
    if (aAi_glob != 12) { bad += 1; }
    if (aAii_glob != 13) { bad += 1; }
    if (arpi_glob != 14) { bad += 1; }
    if (arpii_glob != 15) { bad += 1; }
    if (api_glob != 16) { bad += 1; }
    if (apii_glob != 17) { bad += 1; }
    if (animals0_glob != 18) { bad += 1; }
    if (gh92667_fn() != 0) { bad += 1; }
    return bad;
}
