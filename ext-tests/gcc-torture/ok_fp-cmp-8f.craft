// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-8f.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: FLOAT=float with the fp-cmp-8.c text inlined by hand.
// c-note: __builtin_isunordered/isless/islessequal/isgreater/isgreaterequal/
// c-note: islessgreater become the plain IEEE comparisons (unordered is
// c-note: x != x || y != y); the ternaries become if/else returns, and the
// c-note: bool-to-int comparisons in one_test are sequenced explicitly. The
// c-note: local structs try/test are named try_s/test_s at file scope and
// c-note: loop bounds are literals instead of sizeof.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct try_s { x: f32, y: f32, result: [6]i32 }
struct test_s { pos: (f32, f32, f32, f32) -> f32, neg: (f32, f32, f32, f32) -> f32 }
fn test_isunordered(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if ((x != x) || (y != y)) {
        return a;
    }
    return b;
}
fn test_not_isunordered(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if ((x != x) || (y != y)) {
        return b;
    }
    return a;
}
fn test_isless(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x < y) {
        return a;
    }
    return b;
}
fn test_not_isless(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x < y) {
        return b;
    }
    return a;
}
fn test_islessequal(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x <= y) {
        return a;
    }
    return b;
}
fn test_not_islessequal(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x <= y) {
        return b;
    }
    return a;
}
fn test_isgreater(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x > y) {
        return a;
    }
    return b;
}
fn test_not_isgreater(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x > y) {
        return b;
    }
    return a;
}
fn test_isgreaterequal(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x >= y) {
        return a;
    }
    return b;
}
fn test_not_isgreaterequal(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if (x >= y) {
        return b;
    }
    return a;
}
fn test_islessgreater(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if ((x < y) || (x > y)) {
        return a;
    }
    return b;
}
fn test_not_islessgreater(x: f32, y: f32, a: f32, b: f32) -> f32 {
    if ((x < y) || (x > y)) {
        return b;
    }
    return a;
}
fn one_test(x: f32, y: f32, expected: i32, pos: (f32, f32, f32, f32) -> f32, neg: (f32, f32, f32, f32) -> f32) -> void {
    var pv: f32 = pos(x, y, 1.0 as f32, 2.0 as f32);
    var p1: i32 = 0;
    if (pv == 1.0 as f32) {
        p1 = 1;
    }
    if (p1 != expected) {
        abort();
    }
    var nv: f32 = neg(x, y, 3.0 as f32, 4.0 as f32);
    var n1: i32 = 0;
    if (nv == 4.0 as f32) {
        n1 = 1;
    }
    if (n1 != expected) {
        abort();
    }
}
fn main() -> i32 {
    var data: [14]try_s = [try_s { x: (0.0 / 0.0) as f32, y: (0.0 / 0.0) as f32, result: [1, 0, 0, 0, 0, 0] }, try_s { x: 0.0 as f32, y: (0.0 / 0.0) as f32, result: [1, 0, 0, 0, 0, 0] }, try_s { x: (0.0 / 0.0) as f32, y: 0.0 as f32, result: [1, 0, 0, 0, 0, 0] }, try_s { x: 0.0 as f32, y: 0.0 as f32, result: [0, 0, 1, 0, 1, 0] }, try_s { x: 1.0 as f32, y: 2.0 as f32, result: [0, 1, 1, 0, 0, 1] }, try_s { x: 2.0 as f32, y: 1.0 as f32, result: [0, 0, 0, 1, 1, 1] }, try_s { x: (1.0 / 0.0) as f32, y: 0.0 as f32, result: [0, 0, 0, 1, 1, 1] }, try_s { x: 1.0 as f32, y: (1.0 / 0.0) as f32, result: [0, 1, 1, 0, 0, 1] }, try_s { x: (1.0 / 0.0) as f32, y: (1.0 / 0.0) as f32, result: [0, 0, 1, 0, 1, 0] }, try_s { x: 0.0 as f32, y: -((1.0 / 0.0) as f32), result: [0, 0, 0, 1, 1, 1] }, try_s { x: -((1.0 / 0.0) as f32), y: 1.0 as f32, result: [0, 1, 1, 0, 0, 1] }, try_s { x: -((1.0 / 0.0) as f32), y: -((1.0 / 0.0) as f32), result: [0, 0, 1, 0, 1, 0] }, try_s { x: (1.0 / 0.0) as f32, y: -((1.0 / 0.0) as f32), result: [0, 0, 0, 1, 1, 1] }, try_s { x: -((1.0 / 0.0) as f32), y: (1.0 / 0.0) as f32, result: [0, 1, 1, 0, 0, 1] }];
    var tests: [6]test_s = [test_s { pos: test_isunordered, neg: test_not_isunordered }, test_s { pos: test_isless, neg: test_not_isless }, test_s { pos: test_islessequal, neg: test_not_islessequal }, test_s { pos: test_isgreater, neg: test_not_isgreater }, test_s { pos: test_isgreaterequal, neg: test_not_isgreaterequal }, test_s { pos: test_islessgreater, neg: test_not_islessgreater }];
    for (var i: usize = 0; i < 14; i += 1) {
        for (var j: usize = 0; j < 6; j += 1) {
            one_test(data[i].x, data[i].y, data[i].result[j], tests[j].pos, tests[j].neg);
        }
    }
    exit(0);
    return 0;
}
