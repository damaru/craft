// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm-exclusive-none.c
// tags: sema arm
// review: ok
// c-note: upstream is a -verify test for Armv6-M (thumbv6m): no exclusive
// load/store builtin (ldrex/strex/ldrexd/strexd, any pointer type) is
// available, so every call in the file is an expected error and no call is
// accepted. SafeC has no ARM builtins and no bare-pointer lowering, so the
// builtins are i32 stub fns (unused) and the four test functions keep only
// their accumulate-and-return shape returning 0 -- all error calls are
// dropped so the file checks clean. main is added for run mode.
fn arm_ldrex(addr: i32) -> i32 { return 0; }

fn arm_strex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_ldrexd(addr: i32) -> i32 { return 0; }

fn arm_strexd(val: i32, addr: i32) -> i32 { return 0; }

fn test_ldrex(addr: i32) -> i32 {
    var sum: i32 = 0;
    return sum;
}

fn test_strex(addr: i32) -> i32 {
    var res: i32 = 0;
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
