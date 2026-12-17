// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-4f.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: FLOAT=float with the fp-cmp-4.c text inlined by hand.
// c-note: __builtin_isunordered/isless/islessequal/isgreater/isgreaterequal/
// c-note: islessgreater become the plain IEEE comparisons (unordered is
// c-note: x != x || y != y). Bit-fields become plain c_uint flags (layout is
// c-note: not under test). The parameter named true is renamed expv, the local
// c-note: struct try is named try_s at file scope, and n is the literal 6
// c-note: instead of sizeof(data) / sizeof(data[0]).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct try_s { x: f32, y: f32, unord: c_uint, lt: c_uint, le: c_uint, gt: c_uint, ge: c_uint, lg: c_uint }
fn test_isunordered(x: f32, y: f32, expv: c_uint) -> void {
    var u: bool = (x != x) || (y != y);
    if (u) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn test_isless(x: f32, y: f32, expv: c_uint) -> void {
    if (x < y) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn test_islessequal(x: f32, y: f32, expv: c_uint) -> void {
    if (x <= y) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn test_isgreater(x: f32, y: f32, expv: c_uint) -> void {
    if (x > y) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn test_isgreaterequal(x: f32, y: f32, expv: c_uint) -> void {
    if (x >= y) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn test_islessgreater(x: f32, y: f32, expv: c_uint) -> void {
    var u: bool = (x < y) || (x > y);
    if (u) {
        if (expv == 0) {
            abort();
        }
    } else {
        if (expv != 0) {
            abort();
        }
    }
}
fn main() -> i32 {
    var data: [6]try_s = [try_s { x: (0.0 / 0.0) as f32, y: (0.0 / 0.0) as f32, unord: 1, lt: 0, le: 0, gt: 0, ge: 0, lg: 0 }, try_s { x: 0.0 as f32, y: (0.0 / 0.0) as f32, unord: 1, lt: 0, le: 0, gt: 0, ge: 0, lg: 0 }, try_s { x: (0.0 / 0.0) as f32, y: 0.0 as f32, unord: 1, lt: 0, le: 0, gt: 0, ge: 0, lg: 0 }, try_s { x: 0.0 as f32, y: 0.0 as f32, unord: 0, lt: 0, le: 1, gt: 0, ge: 1, lg: 0 }, try_s { x: 1.0 as f32, y: 2.0 as f32, unord: 0, lt: 1, le: 1, gt: 0, ge: 0, lg: 1 }, try_s { x: 2.0 as f32, y: 1.0 as f32, unord: 0, lt: 0, le: 0, gt: 1, ge: 1, lg: 1 }];
    for (var i: usize = 0; i < 6; i += 1) {
        test_isunordered(data[i].x, data[i].y, data[i].unord);
        test_isless(data[i].x, data[i].y, data[i].lt);
        test_islessequal(data[i].x, data[i].y, data[i].le);
        test_isgreater(data[i].x, data[i].y, data[i].gt);
        test_isgreaterequal(data[i].x, data[i].y, data[i].ge);
        test_islessgreater(data[i].x, data[i].y, data[i].lg);
    }
    exit(0);
    return 0;
}
