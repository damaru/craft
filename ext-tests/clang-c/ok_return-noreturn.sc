// source: refs/rust/src/llvm-project/clang/test/Sema/return-noreturn.c
// tags: sema blocks
// review: fixed E401/ISS-173 migration: read-only global j became const
// c-note: upstream (-fblocks -Wmissing-noreturn) has: test1 calls two block
// literals that loop forever then loops forever itself (expected missing-
// noreturn warning), test2 conditionally loops (no warning), test2_positive
// is __noreturn__ but conditionally loops (expected should-not-return
// warning), test3 is noreturn with while(1) calling an extern foo_test_3
// (no warning), test3_positive is noreturn with while(0) (expected
// should-not-return warning), test4/test5 call test2_positive from
// noreturn fns (no warning), test6 is a block literal cast to void that
// loops forever. SafeC has no blocks, no noreturn attribute and no extern
// bodiless fns here, and an ok_ file must check and run (infinite loops
// would hang), so every loop is bounded by a counter with the noreturn /
// warning outcome encoded in an i32 return: block literals become plain
// calls to bounded helpers block1/block2/block6 (closures/blocks do not
// lower), the noreturn attribute is dropped (plain fns, return instead),
// foo_test_3 becomes a plain fn returning 0 (called, not looped on), j
// keeps its name as a global condition, and the three warn/no-warn cases
// become checks in main. fn main added (the C test has none).
const j: i32 = 0;

fn block1() -> i32 {
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return n;
}

fn block2() -> i32 {
    if (j == 0) {
        var z: i32 = 0;
        return z;
    }
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return n;
}

fn test1() -> i32 {
    var a: i32 = block1();
    var b: i32 = block2();
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return a + b + n;
}

fn test2() -> i32 {
    if (j == 0) {
        return 0;
    }
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return n;
}

fn test2_positive() -> i32 {
    if (j == 0) {
        return 0;
    }
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return n;
}

fn foo_test_3() -> i32 {
    return 0;
}

fn test3(arg: i32) -> i32 {
    var n: i32 = 0;
    while (1 == 1) {
        var v: i32 = foo_test_3();
        n += v;
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return arg + n;
}

fn test3_positive(arg: i32) -> i32 {
    var n: i32 = 0;
    while (0 == 1) {
        var v: i32 = foo_test_3();
        n += v;
    }
    return arg - n;
}

fn test4() -> i32 {
    return test2_positive();
}

fn test5() -> i32 {
    return test2_positive();
}

fn block6() -> i32 {
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) {
            break;
        }
    }
    return n;
}

fn test6() -> i32 {
    return block6();
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1() != 2) {
        bad += 1;
    }
    if (test2() != 0) {
        bad += 1;
    }
    if (test2_positive() != 0) {
        bad += 1;
    }
    if (test3(0) != 1) {
        bad += 1;
    }
    if (test3_positive(0) != 0) {
        bad += 1;
    }
    if (test4() != 0) {
        bad += 1;
    }
    if (test5() != 0) {
        bad += 1;
    }
    if (test6() != 1) {
        bad += 1;
    }
    return bad;
}
