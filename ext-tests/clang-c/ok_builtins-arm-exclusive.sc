// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm-exclusive.c
// tags: sema arm
// review: ok
// c-note: upstream is a -verify test for Armv7-A: ldrex/strex/ldaex/stlex
// accept 1/2/4/8-byte scalar pointer types (char, short, int, long long,
// float, double, volatile variants) and pointer-to-pointer forms, while
// ldrexd/strexd accept only 8-byte types; struct-pointer arguments, __int128
// pointers, const-discarding warnings and wrong-arity calls are expected
// errors. SafeC has no ARM builtins, no __int128 and no bare-pointer
// lowering, so each builtin is a stub fn with i32 arguments and an i32
// return (pointer/value types flattened to integers; float/double stored
// values become 42/-1, struct-pointer arguments become the integer addr,
// and the *ptr / ->a dereference forms reduce to the plain call). Only the
// accepted calls remain -- one per accepted pointer size per builtin, with
// the ldrexd/strexd bodies keeping just their two accepted 8-byte calls --
// and the expected-error calls are dropped so the file checks clean.
// test_clrex keeps its accepted zero-argument call. main added for run mode.
struct Simple { a: c_char, b: c_char }

fn arm_ldrex(addr: i32) -> i32 { return 0; }

fn arm_strex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_ldrexd(addr: i32) -> i32 { return 0; }

fn arm_strexd(val: i32, addr: i32) -> i32 { return 0; }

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
    res |= arm_strex(0, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    res |= arm_strex(42, addr);
    return res;
}

fn test_ldrexd(addr: i32) -> i32 {
    var sum: i32 = 0;
    sum += arm_ldrexd(addr);
    sum += arm_ldrexd(addr);
    return sum;
}

fn test_strexd(addr: i32) -> i32 {
    var res: i32 = 0;
    res |= arm_strexd(42, addr);
    res |= arm_strexd(42, addr);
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
    if (test_ldrexd(0) != 0) { bad += 1; }
    if (test_strexd(0) != 0) { bad += 1; }
    if (test_ldaex(0) != 0) { bad += 1; }
    if (test_stlex(0) != 0) { bad += 1; }
    test_clrex();
    var s: Simple = Simple { a: 0, b: 0 };
    bad += s.a as i32;
    bad += s.b as i32;
    return bad;
}
