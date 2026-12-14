// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm64-exclusive.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test for arm64: ldrex/strex/ldaex/stlex
// accept 1/2/4/8/16-byte scalar pointer types (char .. __int128, float,
// double, volatile variants) and pointer-to-pointer forms; struct-pointer
// arguments, const-discarding warnings and wrong-arity calls are expected
// errors. SafeC has no ARM builtins, no __int128 and no bare-pointer
// lowering, so each builtin is a stub fn with i32 arguments and an i32
// return (pointer/value types flattened to integers; float/double/__int128
// stored values and struct-pointer arguments become 42/0, and the *ptr /
// ->a dereference forms reduce to the plain call). Only the accepted calls
// remain, one per accepted pointer size per builtin, and the
// expected-error calls are dropped so the file checks clean. test_clrex
// keeps its accepted zero-argument call (the one-argument call was an
// expected error). main is added for run mode.
struct Simple { a: c_char, b: c_char }

fn arm_ldrex(addr: i32) -> i32 { return 0; }

fn arm_strex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_ldaex(addr: i32) -> i32 { return 0; }

fn arm_stlex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_clrex() -> void {}

fn test_ldrex(addr: i32) -> i32 {
    var sum: i32 = 0;
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    sum += arm_ldrex(addr);
    return sum;
}

fn test_strex(addr: i32) -> i32 {
    var res: i32 = 0;
    res |= arm_strex(4, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(0, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    return res;
}

fn test_ldaex(addr: i32) -> i32 {
    var sum: i32 = 0;
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    sum += arm_ldaex(addr);
    return sum;
}

fn test_stlex(addr: i32) -> i32 {
    var res: i32 = 0;
    res |= arm_stlex(4, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(0, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    res |= arm_stlex(42, addr);
    return res;
}

fn test_clrex() -> void {
    arm_clrex();
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_ldrex(0) != 0) { bad += 1; }
    if (test_strex(0) != 0) { bad += 1; }
    if (test_ldaex(0) != 0) { bad += 1; }
    if (test_stlex(0) != 0) { bad += 1; }
    test_clrex();
    var s: Simple = Simple { a: 0, b: 0 };
    bad += s.a as i32;
    bad += s.b as i32;
    return bad;
}
