// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr38016.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the #include "fp-cmp-8.c" is inlined by hand above its
// c-note: FLOAT macro defaults to double, spelled f64. NAN and INF
// c-note: become the nan_d/inf_d union bit-pattern helpers (as in
// c-note: ok_copysign2.sc). __builtin_isunordered and friends become
// c-note: plain IEEE comparisons: unordered is x != x || y != y for
// c-note: NaNs, and the ordered predicates keep their C meaning
// c-note: (false when unordered), with islessgreater as
// c-note: x < y || x > y. The static const data/tests tables become
// c-note: locals in main (a const aggregate with float elements is
// c-note: rejected) and n = sizeof(data)/sizeof(data[0]) becomes
// c-note: the literal 14. exit(0) becomes return 0 from main. The
// c-note: function-pointer calls (*pos)(...) spell pos(...).
union DB {
    u: u64,
    d: f64
}
extern "C" {
    fn abort() -> void;
}
fn inf_d() -> f64 {
    var b: DB = DB { u: (2047 as u64) << (52 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn nan_d() -> f64 {
    var b: DB = DB { u: (32760 as u64) << (48 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn pred_isunordered(x: f64, y: f64) -> bool {
    return x != x || y != y;
}
fn pred_isless(x: f64, y: f64) -> bool {
    return x < y;
}
fn pred_islessequal(x: f64, y: f64) -> bool {
    return x <= y;
}
fn pred_isgreater(x: f64, y: f64) -> bool {
    return x > y;
}
fn pred_isgreaterequal(x: f64, y: f64) -> bool {
    return x >= y;
}
fn pred_islessgreater(x: f64, y: f64) -> bool {
    return x < y || x > y;
}
fn test_isunordered(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_isunordered(x, y)) {
        return a;
    }
    return b;
}
fn test_not_isunordered(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_isunordered(x, y))) {
        return a;
    }
    return b;
}
fn test_isless(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_isless(x, y)) {
        return a;
    }
    return b;
}
fn test_not_isless(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_isless(x, y))) {
        return a;
    }
    return b;
}
fn test_islessequal(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_islessequal(x, y)) {
        return a;
    }
    return b;
}
fn test_not_islessequal(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_islessequal(x, y))) {
        return a;
    }
    return b;
}
fn test_isgreater(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_isgreater(x, y)) {
        return a;
    }
    return b;
}
fn test_not_isgreater(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_isgreater(x, y))) {
        return a;
    }
    return b;
}
fn test_isgreaterequal(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_isgreaterequal(x, y)) {
        return a;
    }
    return b;
}
fn test_not_isgreaterequal(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_isgreaterequal(x, y))) {
        return a;
    }
    return b;
}
fn test_islessgreater(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (pred_islessgreater(x, y)) {
        return a;
    }
    return b;
}
fn test_not_islessgreater(x: f64, y: f64, a: f64, b: f64) -> f64 {
    if (!(pred_islessgreater(x, y))) {
        return a;
    }
    return b;
}
struct try_t {
    x: f64,
    y: f64,
    result: [6]i32
}
struct test_t {
    pos: (f64, f64, f64, f64) -> f64,
    neg: (f64, f64, f64, f64) -> f64
}
fn one_test(x: f64, y: f64, expected: i32, pos: (f64, f64, f64, f64) -> f64, neg: (f64, f64, f64, f64) -> f64) -> void {
    var got1: i32 = if (pos(x, y, 1.0, 2.0) == 1.0) { 1 } else { 0 };
    if (got1 != expected) {
        abort();
    }
    var got2: i32 = if (neg(x, y, 3.0, 4.0) == 4.0) { 1 } else { 0 };
    if (got2 != expected) {
        abort();
    }
}
fn main() -> i32 {
    var nanv: f64 = nan_d();
    var infv: f64 = inf_d();
    var ninfv: f64 = -infv;
    var zv: f64 = 0.0;
    var data: [14]try_t = [try_t { x: nanv, y: nanv, result: [1, 0, 0, 0, 0, 0] }, try_t { x: zv, y: nanv, result: [1, 0, 0, 0, 0, 0] }, try_t { x: nanv, y: zv, result: [1, 0, 0, 0, 0, 0] }, try_t { x: zv, y: zv, result: [0, 0, 1, 0, 1, 0] }, try_t { x: 1.0, y: 2.0, result: [0, 1, 1, 0, 0, 1] }, try_t { x: 2.0, y: 1.0, result: [0, 0, 0, 1, 1, 1] }, try_t { x: infv, y: zv, result: [0, 0, 0, 1, 1, 1] }, try_t { x: zv, y: infv, result: [0, 1, 1, 0, 0, 1] }, try_t { x: infv, y: infv, result: [0, 0, 1, 0, 1, 0] }, try_t { x: zv, y: ninfv, result: [0, 0, 0, 1, 1, 1] }, try_t { x: ninfv, y: 1.0, result: [0, 1, 1, 0, 0, 1] }, try_t { x: ninfv, y: ninfv, result: [0, 0, 1, 0, 1, 0] }, try_t { x: infv, y: ninfv, result: [0, 0, 0, 1, 1, 1] }, try_t { x: ninfv, y: infv, result: [0, 1, 1, 0, 0, 1] }];
    var tests: [6]test_t = [test_t { pos: test_isunordered, neg: test_not_isunordered }, test_t { pos: test_isless, neg: test_not_isless }, test_t { pos: test_islessequal, neg: test_not_islessequal }, test_t { pos: test_isgreater, neg: test_not_isgreater }, test_t { pos: test_isgreaterequal, neg: test_not_isgreaterequal }, test_t { pos: test_islessgreater, neg: test_not_islessgreater }];
    for (var i: i32 = 0; i < 14; i += 1) {
        for (var j: i32 = 0; j < 6; j += 1) {
            one_test(data[i as usize].x, data[i as usize].y, data[i as usize].result[j as usize], tests[j as usize].pos, tests[j as usize].neg);
        }
    }
    return 0;
}
