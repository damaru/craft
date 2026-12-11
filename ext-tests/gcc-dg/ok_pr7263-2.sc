// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr7263-2.c
// tags: portable needs-cpp c99
// c-note: hand-resolved: pr7263-2.h defines BIG_EXT as __extension__(0x1b27da572ef3cd86ULL) and BIG as 0x1b27da572ef3cd86ULL; __extension__ dropped (SafeC has no such keyword, c_ulonglong literal kept). dg pedantic-errors are not reproduced by checker. main added (compile-only file).
fn bar() -> c_ulonglong {
    return 0x1b27da572ef3cd86;
}
fn bar2() -> c_ulonglong {
    return 0x1b27da572ef3cd86;
}
fn bar3() -> c_ulonglong {
    return 0x1b27da572ef3cd86;
}
fn bar4() -> c_ulonglong {
    return 0x1b27da572ef3cd86;
}
fn main() -> i32 {
    return 0;
}
