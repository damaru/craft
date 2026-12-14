// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm-exclusive-124.c
// tags: sema arm
// review: ok
// c-note: upstream is a -verify test for thumbv7m/thumbv8m.main/armv8.1m.main:
// ldrex/strex accept 1-, 2- and 4-byte pointer types but not long long, and
// the eight-byte ldrexd/strexd builtins are unavailable (all expected
// errors). SafeC has no ARM builtins and no bare-pointer lowering, so each
// builtin is a stub fn taking i32 (pointer and value flattened to integers;
// the float/double value arguments in the dropped strexd cases would have
// become 42). Only the accepted char/short/int pointer calls remain, one
// per pointer size per builtin; the long-long and ldrexd/strexd calls are
// dropped so the file checks clean. main is added for run mode.
fn arm_ldrex(addr: i32) -> i32 { return 0; }

fn arm_strex(val: i32, addr: i32) -> i32 { return 0; }

fn arm_ldrexd(addr: i32) -> i32 { return 0; }

fn arm_strexd(val: i32, addr: i32) -> i32 { return 0; }

fn test_ldrex(addr: i32) -> i32 {
    var sum: i32 = 0;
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
