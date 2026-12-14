// source: refs/rust/src/llvm-project/clang/test/C/C11/n1482.c
// tags: conformance c11
// review: ok
// c-note: upstream is expected-no-diagnostics: #include <stdatomic.h> then
// #error if any of ATOMIC_BOOL/CHAR/CHAR16_T/CHAR32_T/WCHAR_T/SHORT/INT/
// LONG/LLONG/POINTER_LOCK_FREE, ATOMIC_VAR_INIT or atomic_init macro is
// missing. SafeC has no <stdatomic.h>, no _Atomic, no lock-free macros and
// no preprocessor defined-checks, so presence is modelled by item consts
// named after each upstream macro (value 1 = defined) and atomic_init as a
// helper fn returning its argument; main (added; upstream C has none)
// checks each is defined/non-zero, ATOMIC_VAR_INIT-shaped init as 0 is
// not asserted (upstream only checks defined). Const items use literal
// initialisers only (item-level shift init would be a gap).
const atomic_bool_lock_free: i32 = 1;
const atomic_char_lock_free: i32 = 1;
const atomic_char16_t_lock_free: i32 = 1;
const atomic_char32_t_lock_free: i32 = 1;
const atomic_wchar_t_lock_free: i32 = 1;
const atomic_short_lock_free: i32 = 1;
const atomic_int_lock_free: i32 = 1;
const atomic_long_lock_free: i32 = 1;
const atomic_llong_lock_free: i32 = 1;
const atomic_pointer_lock_free: i32 = 1;
const atomic_var_init: i32 = 1;
fn atomic_init(v: i32) -> i32 {
    return v;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (atomic_bool_lock_free != 1) { bad += 1; }
    if (atomic_char_lock_free != 1) { bad += 1; }
    if (atomic_char16_t_lock_free != 1) { bad += 1; }
    if (atomic_char32_t_lock_free != 1) { bad += 1; }
    if (atomic_wchar_t_lock_free != 1) { bad += 1; }
    if (atomic_short_lock_free != 1) { bad += 1; }
    if (atomic_int_lock_free != 1) { bad += 1; }
    if (atomic_long_lock_free != 1) { bad += 1; }
    if (atomic_llong_lock_free != 1) { bad += 1; }
    if (atomic_pointer_lock_free != 1) { bad += 1; }
    if (atomic_var_init != 1) { bad += 1; }
    if (atomic_init(1) != 1) { bad += 1; }
    return bad;
}
