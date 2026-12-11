// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/source_date_epoch-3.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with SOURCE_DATE_EPOCH=630333296; the test
// c-note: scans the preprocessed output for "Dec 22 1989" and
// c-note: "12:34:56" from file-scope `const char *date = __DATE__;`
// c-note: and `const char *time = __TIME__;`. SafeC has no
// c-note: preprocessor output to scan and no __DATE__/__TIME__
// c-note: macros, so they are hand-resolved to the epoch literals;
// C's `const char *` becomes item-level const str (never
// c-note: re-assigned). main added (preprocess-only file).
const date: str = "Dec 22 1989";
const time: str = "12:34:56";
fn main() -> i32 {
    return 0;
}
