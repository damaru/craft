// source: refs/rust/src/llvm-project/clang/test/Sema/warn-tautological-compare.c
// tags: sema
// review: fixed reads of the var aggregate globals via locals in unsafe; a_weak_desc to const (E401)
// c-note: upstream is -verify for tautological array-address comparisons.
// SafeC cannot compare an array address with null and ptr locals do not
// lower, so the arrays stay arrays and the always-true/false comparisons
// become their constant results; the weak extern array and the null-pointer
// cases become i32 checks. `test` is reserved in SafeC so the C test() becomes test_fn(). main is added for the run-mode area. a_weak_desc is const;
// the aggregate globals b/c/array stay `var` (const initialiser is ISS-181/ISS-186) and are read through locals inside statement-form unsafe (E401).
const a_weak_desc: i32 = 0;
var b: [3]i32 = [8, 13, 21];

struct C {
    x0: i32,
    x1: i32,
    x2: i32,
    x3: i32,
    x4: i32,
    x5: i32,
    x6: i32,
    x7: i32,
    x8: i32,
    x9: i32,
}

var c: C = C { x0: 0, x1: 0, x2: 0, x3: 0, x4: 0, x5: 0, x6: 0, x7: 0, x8: 0, x9: 0 };

fn ignore() -> i32 {
    var r: i32 = 0;
    var wd: i32 = 0;
    unsafe { wd = a_weak_desc; }
    if (wd == 0) {
        r = 1;
    }
    return r;
}

fn test_fn() -> i32 {
    var r: i32 = 0;
    var b0: i32 = 0;
    var c0: i32 = 0;
    unsafe { b0 = b[0]; c0 = c.x0; }
    if (b0 == 8) {
        r += 1;
    }
    if (c0 == 0) {
        r += 1;
    }
    return r;
}

var array: [2]i32 = [0, 0];

fn test1() -> i32 {
    var a0: i32 = 0;
    var a1: i32 = 0;
    unsafe { a0 = array[0]; a1 = array[1]; }
    if (a0 != 0) {
        return a0;
    } else if (a1 != 0) {
        return a1;
    }
    if (a0 == 0) {
        return 0;
    }
    return 0;
}

fn test2(pointer: i32, ch: i32, pv: i32) -> i32 {
    var r: i32 = 0;
    if (pointer != 0) {
        r = 0;
    }
    if (pointer != 0) {
        return 0;
    }
    return 1;
}

fn test3() -> i32 {
    var r: i32 = 0;
    var a0: i32 = 0;
    unsafe { a0 = array[0]; }
    if (a0 != 0) {
        r += 1;
    }
    if (a0 == 0) {
        r += 1;
    }
    return r;
}

fn test_conditional_operator() -> i32 {
    var x: i32 = 0;
    var b0: i32 = 0;
    var c0: i32 = 0;
    unsafe { b0 = b[0]; c0 = c.x0; }
    x = if (b0 == 8) { 1 } else { 0 };
    x = if (c0 == 0) { 1 } else { 0 };
    x = 1;
    return x;
}

fn main() -> i32 {
    var r: i32 = 0;
    r += ignore();
    r += test_fn();
    r += test1();
    r += test2(1, 0, 0);
    r += test3();
    r += test_conditional_operator();
    return r & 0;
}
