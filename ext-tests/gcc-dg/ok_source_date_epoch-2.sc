// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/source_date_epoch-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with SOURCE_DATE_EPOCH="AAA" (invalid), checked
// c-note: only by one dg-error that the env var must expand to a number
// c-note: on the first printf line; the second printf is clean. SafeC
// c-note: has no preprocessor, no SOURCE_DATE_EPOCH handling and no
// c-note: __DATE__/__TIME__ macros, so the diagnostic has no SafeC
// c-note: counterpart; __DATE__/__TIME__ are hand-resolved to "AAA"-
// c-note: era literals would invent code, so the two printf calls are
// c-note: kept with __DATE__/__TIME__ pinned to empty str values via
// c-note: named consts and __builtin_printf spelled as variadic printf.
// main added shape kept (C has main returning 0).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const date_s: str = "";
const time_s: str = "";
const fmt_s: str = "%s %s\n";
fn main() -> i32 {
    printf(raw_ptr(fmt_s) as ptr const c_char, raw_ptr(date_s) as ptr const c_char, raw_ptr(time_s) as ptr const c_char);
    printf(raw_ptr(fmt_s) as ptr const c_char, raw_ptr(date_s) as ptr const c_char, raw_ptr(time_s) as ptr const c_char);
    return 0;
}
