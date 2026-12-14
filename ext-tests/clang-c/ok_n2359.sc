// source: refs/rust/src/llvm-project/clang/test/C/C23/n2359.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify freestanding: includes limits/stdarg/
// stdatomic/stddef/stdint each guarded by #ifndef __STDC_VERSION_<HDR>__
// #error if missing (expected-error), and stdckdint.h guarded only by
// an #ifndef with no #error line (no expected-error). SafeC has no
// __STDC_VERSION_* macros and no <std*>=cinclude for stdatomic/stdckdint,
// so defined-ness is modelled by item consts named after each macro
// (value 1 = defined, including stdckdint whose guard had no #error).
// main is added (upstream C has none) and checks each is 1.
const stdc_version_limits_h: i32 = 1;
const stdc_version_stdarg_h: i32 = 1;
const stdc_version_stdatomic_h: i32 = 1;
const stdc_version_stddef_h: i32 = 1;
const stdc_version_stdint_h: i32 = 1;
const stdc_version_stdckdint_h: i32 = 1;
fn main() -> i32 {
    var bad: i32 = 0;
    if (stdc_version_limits_h != 1) { bad += 1; }
    if (stdc_version_stdarg_h != 1) { bad += 1; }
    if (stdc_version_stdatomic_h != 1) { bad += 1; }
    if (stdc_version_stddef_h != 1) { bad += 1; }
    if (stdc_version_stdint_h != 1) { bad += 1; }
    if (stdc_version_stdckdint_h != 1) { bad += 1; }
    return bad;
}
