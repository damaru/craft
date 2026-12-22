// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm64.c
// tags: sema arm64
// review: fixed the stub __clear_cache keeps its upstream name (it had been renamed clear_cache)
// c-note: upstream is -verify for arm64-apple-ios: __clear_cache arity,
// __builtin_arm_dmb/dsb/isb/prefetch/range_prefetch/range_prefetch_x
// immediate-range errors and __builtin_arm_trap constant-argument
// errors (short/unsigned short params) are the expected diagnostics;
// __clear_cache(start,end) on char*/void* is the accepted form under
// TEST1. An ok_ test must check clean, so: every pointer flattens to
// i32 (local/global ptr and most derefs do not lower -- clear-cache
// pointer params become i32 descriptors); each builtin becomes a stub
// fn over i32 (prefetch stubs take the same arities); every out-of-
// range immediate is replaced by the low end of its range keeping the
// call (dmb 16->0, dsb 17->0, isb 18->0, prefetch rw/loc/policy/strm
// out-of-range fields ->0, range_prefetch_x offsets ->0); __builtin_arm_
// trap keeps its accepted constants (42, 65535, -1, and 65536 whose
// warning is dropped) and the non-constant short/unsigned short
// arguments become 0 (c_short/c_ushort params flatten, and 0 as
// c_uint-style immediates are plain i32 literals here); the zero-arg
// __clear_cache() error becomes the accepted two-descriptor call. The
// TEST1 #ifdef is dropped (its __clear_cache declaration is redundant
// with the calls). main is added for run mode (the C test has none)
// calling each test fn with 0 descriptors.
fn __clear_cache(lo: i32, hi: i32) -> void {
    if (lo == 9999) { }
    if (hi == 9999) { }
}

fn arm_dmb(option: i32) -> void {
    if (option == 9999) { }
}

fn arm_dsb(option: i32) -> void {
    if (option == 9999) { }
}

fn arm_isb(option: i32) -> void {
    if (option == 9999) { }
}

fn arm_prefetch(addr: i32, rw: i32, loc: i32, policy: i32, strm: i32) -> void {
    if (addr == 9999) { }
    if (rw == 9999) { }
    if (loc == 9999) { }
    if (policy == 9999) { }
    if (strm == 9999) { }
}

fn arm_range_prefetch(addr: i32, size: i32, stride: i32, policy: i32) -> void {
    if (addr == 9999) { }
    if (size == 9999) { }
    if (stride == 9999) { }
    if (policy == 9999) { }
}

fn arm_range_prefetch_x(addr: i32, size: i32, stride: i32, base: i32, ahead: i32, behind: i32, policy: i32) -> void {
    if (addr == 9999) { }
    if (size == 9999) { }
    if (stride == 9999) { }
    if (base == 9999) { }
    if (ahead == 9999) { }
    if (behind == 9999) { }
    if (policy == 9999) { }
}

fn arm_trap(imm: i32) -> void {
    if (imm == 9999) { }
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

fn test_memory_barriers() -> void {
    arm_dmb(0);
    arm_dsb(0);
    arm_isb(0);
}

fn test_prefetch() -> void {
    arm_prefetch(0, 0, 0, 0, 0);
    arm_prefetch(0, 0, 0, 0, 0);
    arm_prefetch(0, 0, 0, 0, 0);
    arm_prefetch(0, 0, 0, 0, 0);
}

fn test_range_prefetch() -> void {
    arm_range_prefetch(0, 0, 0, 0);
    arm_range_prefetch(0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
    arm_range_prefetch_x(0, 0, 0, 0, 0, 0, 0);
}

fn test_trap(s: i32, us: i32) -> void {
    arm_trap(42);
    arm_trap(65535);
    arm_trap(-1);
    arm_trap(65536);
    arm_trap(0);
    arm_trap(0);
    if (s == 9999) { }
    if (us == 9999) { }
}

fn main() -> i32 {
    test_clear_cache_chars(0, 0);
    test_clear_cache_voids(0, 0);
    test_clear_cache_no_args();
    test_memory_barriers();
    test_prefetch();
    test_range_prefetch();
    test_trap(0, 0);
    return 0;
}
