// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm-exclusive-4.c
// tags: sema arm
// review: ok
// c-note: upstream is a -verify test for Armv6 (non-M): the ldrex/strex
// builtins accept only pointers to 4-byte types, and the doubleword
// ldrexd/strexd builtins are unavailable (every call an expected error).
// SafeC has no ARM builtins, no __int128 and no bare-pointer lowering, so
// each builtin is a stub fn taking i32 (pointer and value flattened to
// integers; the value passed for a float/double case becomes 42), and only
// the accepted int* calls remain -- char/short/long-long pointer calls and
// all ldrexd/strexd calls (and the C casts between pointer types) are
// dropped so the file checks clean. The ldrexd/strexd test functions keep
// their shape returning 0. main is added for run mode.
fn arm_ldrex(addr: i32) -> i32 { return 0; }

fn arm_strex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_ldrexd(addr: i32) -> i32 { return 0; }

fn arm_strexd(val: i32, addr: i32) -> i32 { return 0; }

fn test_ldrex(addr: i32) -> i32 {
    var sum: i32 = 0;
    sum += arm_ldrex(addr);
    return sum;
}

fn test_strex(addr: i32) -> i32 {
    var res: i32 = 0;
    res |= arm_strex(42, addr);
    return res;
}

fn test_ldrexd(addr: i32) -> i32 {
    var sum: i32 = 0;
    return sum;
}

fn test_strexd(addr: i32) -> i32 {
    var res: i32 = 0;
    return res;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_ldrex(0) != 0) { bad += 1; }
    if (test_strex(0) != 0) { bad += 1; }
    if (test_ldrexd(0) != 0) { bad += 1; }
    if (test_strexd(0) != 0) { bad += 1; }
    return bad;
}
