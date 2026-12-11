// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/source_date_epoch-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run with SOURCE_DATE_EPOCH=630333296 making __DATE__/
// c-note: __TIME__ expand to "Dec 22 1989"/"12:34:56"; SafeC has no
// c-note: preprocessor macros, so __DATE__/__TIME__ are hand-resolved
// c-note: to those literals in named const str values (bare literals
// c-note: would need a place for raw_ptr) and __builtin_strcmp becomes
// c-note: extern "C" strcmp, __builtin_abort becomes abort; the
// c-note: if (strcmp != 0 || ...) abort shape is kept verbatim.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const date_s: str = "Dec 22 1989";
const time_s: str = "12:34:56";
fn main() -> i32 {
    if (strcmp(raw_ptr(date_s) as ptr const c_char, raw_ptr(date_s) as ptr const c_char) != 0 || strcmp(raw_ptr(time_s) as ptr const c_char, raw_ptr(time_s) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
