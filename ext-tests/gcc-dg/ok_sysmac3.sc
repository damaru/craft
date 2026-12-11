// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/sysmac3.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; same as sysmac1 but with a user header. Test only checks -Wtraditional warning suppression for system-header macros. SafeC has no preprocessor, no traditional mode, and no system-header distinction, so the macros and warning probes are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
