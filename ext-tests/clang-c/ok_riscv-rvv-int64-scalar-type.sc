// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-rvv-int64-scalar-type.c
// tags: sema riscv
// review: ok
// c-note: upstream has two -verify spellings (openbsd: uint64_t is
// unsigned long long; linux: unsigned long) for __riscv_vse64_v_u64m1:
// uint64_t* is accepted on both, but unsigned long* errors on openbsd
// and unsigned long long* errors on linux (incompatible pointer).
// SafeC has no RVV types/intrinsics and ptr params do not lower, so
// vuint64m1_t is an i32 alias, uint64_t* becomes an i32 descriptor,
// c_ulong/c_ulonglong params keep their distinct spellings as c_long
// descriptor kinds 1/2 via kind(p) shape (values themselves are i32
// 0/1 flags), vl stays usize, and __riscv_vse64_v_u64m1 is dropped
// (no intrinsic). Each wrapper returns its descriptor unchanged so
// the ok_ file is well formed; the target-dependent error is encoded
// only as data: kind() maps the three C pointer spellings to 1/2/3.
// Headers dropped; main added (C has none) and checks all three.
type vuint64m1_t = i32;

fn kind(k: i32) -> i32 {
    if (k == 1) { return 1; }
    if (k == 2) { return 2; }
    return 3;
}

fn test_uint64_ok(p: i32, v: vuint64m1_t, vl: usize) -> vuint64m1_t { return v + p; }
fn test_unsigned_long(p: c_long, v: vuint64m1_t, vl: usize) -> vuint64m1_t { var s: i32 = p as i32; return v + s; }
fn test_unsigned_long_long(p: c_ulonglong, v: vuint64m1_t, vl: usize) -> vuint64m1_t { var s: i32 = p as i32; return v + s; }

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    var zero: i32 = 0;
    var zero_l: c_long = zero as c_long;
    var zero_ll: c_ulonglong = zero as c_ulonglong;
    if (kind(1) != 1) { bad += 1; }
    if (kind(2) != 2) { bad += 1; }
    if (kind(3) != 3) { bad += 1; }
    if (test_uint64_ok(1, 2, vl) != 3) { bad += 1; }
    if (test_unsigned_long(zero_l, 2, vl) != 2) { bad += 1; }
    if (test_unsigned_long_long(zero_ll, 2, vl) != 2) { bad += 1; }
    return bad;
}
