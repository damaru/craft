// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-5.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __builtin_isunordered/isless/islessequal/isgreater/isgreaterequal/
// c-note: islessgreater become the plain IEEE comparisons (unordered is
// c-note: x != x || y != y), sequenced to i32 0/1; the not_ forms invert the
// c-note: condition. The local structs try/test are named try_s/test_s at file
// c-note: scope, loop bounds are literals instead of sizeof, and the
// c-note: !expected comparison in one_test is sequenced explicitly.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct try_s { x: f64, y: f64, result: [6]i32 }
struct test_s { pos: (f64, f64) -> i32, neg: (f64, f64) -> i32 }
fn test_isunordered(x: f64, y: f64) -> i32 {
    if ((x != x) || (y != y)) {
        return 1;
    }
    return 0;
}
fn test_not_isunordered(x: f64, y: f64) -> i32 {
    if ((x != x) || (y != y)) {
        return 0;
    }
    return 1;
}
fn test_isless(x: f64, y: f64) -> i32 {
    if (x < y) {
        return 1;
    }
    return 0;
}
fn test_not_isless(x: f64, y: f64) -> i32 {
    if (x < y) {
        return 0;
    }
    return 1;
}
fn test_islessequal(x: f64, y: f64) -> i32 {
    if (x <= y) {
        return 1;
    }
    return 0;
}
fn test_not_islessequal(x: f64, y: f64) -> i32 {
    if (x <= y) {
        return 0;
    }
    return 1;
}
fn test_isgreater(x: f64, y: f64) -> i32 {
    if (x > y) {
        return 1;
    }
    return 0;
}
fn test_not_isgreater(x: f64, y: f64) -> i32 {
    if (x > y) {
        return 0;
    }
    return 1;
}
fn test_isgreaterequal(x: f64, y: f64) -> i32 {
    if (x >= y) {
        return 1;
    }
    return 0;
}
fn test_not_isgreaterequal(x: f64, y: f64) -> i32 {
    if (x >= y) {
        return 0;
    }
    return 1;
}
fn test_islessgreater(x: f64, y: f64) -> i32 {
    if ((x < y) || (x > y)) {
        return 1;
    }
    return 0;
}
fn test_not_islessgreater(x: f64, y: f64) -> i32 {
    if ((x < y) || (x > y)) {
        return 0;
    }
    return 1;
}
fn one_test(x: f64, y: f64, expected: i32, pos: (f64, f64) -> i32, neg: (f64, f64) -> i32) -> void {
    var pv: i32 = pos(x, y);
    if (pv != expected) {
        abort();
    }
    var nv: i32 = neg(x, y);
    var negexp: i32 = 1;
    if (expected != 0) {
        negexp = 0;
    }
    if (nv != negexp) {
        abort();
    }
}
fn main() -> i32 {
    var data: [6]try_s = [try_s { x: 0.0 / 0.0, y: 0.0 / 0.0, result: [1, 0, 0, 0, 0, 0] }, try_s { x: 0.0, y: 0.0 / 0.0, result: [1, 0, 0, 0, 0, 0] }, try_s { x: 0.0 / 0.0, y: 0.0, result: [1, 0, 0, 0, 0, 0] }, try_s { x: 0.0, y: 0.0, result: [0, 0, 1, 0, 1, 0] }, try_s { x: 1.0, y: 2.0, result: [0, 1, 1, 0, 0, 1] }, try_s { x: 2.0, y: 1.0, result: [0, 0, 0, 1, 1, 1] }];
    var tests: [6]test_s = [test_s { pos: test_isunordered, neg: test_not_isunordered }, test_s { pos: test_isless, neg: test_not_isless }, test_s { pos: test_islessequal, neg: test_not_islessequal }, test_s { pos: test_isgreater, neg: test_not_isgreater }, test_s { pos: test_isgreaterequal, neg: test_not_isgreaterequal }, test_s { pos: test_islessgreater, neg: test_not_islessgreater }];
    for (var i: usize = 0; i < 6; i += 1) {
        for (var j: usize = 0; j < 6; j += 1) {
            one_test(data[i].x, data[i].y, data[i].result[j], tests[j].pos, tests[j].neg);
        }
    }
    exit(0);
    return 0;
}
