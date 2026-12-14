// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-aarch64.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks __clear_cache with char* and void* arguments is
// accepted (the TEST1 branch redeclares it), and a zero-argument call is an
// expected error. SafeC has no builtins, so __clear_cache is a stub fn; the
// bare ptr parameters do not lower, so the start/end pointers become i32
// offsets. The no-argument error call is dropped (well-formed calls only).
// main is added for run mode (the C test is -fsyntax-only).
fn __clear_cache(lo: i32, hi: i32) -> void {
}

fn test_clear_cache_chars(lo: i32, hi: i32) -> void {
    __clear_cache(lo, hi);
}

fn test_clear_cache_voids(lo: i32, hi: i32) -> void {
    __clear_cache(lo, hi);
}

fn test_clear_cache_no_args() -> void {
    __clear_cache(0, 0);
}

fn main() -> i32 {
    test_clear_cache_chars(0, 0);
    test_clear_cache_voids(0, 0);
    test_clear_cache_no_args();
    return 0;
}
