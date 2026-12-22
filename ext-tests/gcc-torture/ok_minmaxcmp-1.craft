// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/minmaxcmp-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: the func/funcs/test macro families (24 generated _Bool
// c-note: functions, plain and volatile) are concretized to one calc
// c-note: function parameterised by the min/max selector and the
// c-note: comparison selector; the volatile variants are pure copies, so
// c-note: calcv just calls calc (volatile has no effect on pure integer
// c-note: comparisons). __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn calc(op1: i32, op2: i32, a: i32, b: i32) -> bool {
    var mn: i32 = a;
    if (b < a) {
        mn = b;
    }
    var mx: i32 = a;
    if (b > a) {
        mx = b;
    }
    var x: i32 = mn;
    if (op1 == 1) {
        x = mx;
    }
    if (op2 == 0) {
        return x < a;
    }
    if (op2 == 1) {
        return x <= a;
    }
    if (op2 == 2) {
        return x == a;
    }
    if (op2 == 3) {
        return x != a;
    }
    if (op2 == 4) {
        return x > a;
    }
    return x >= a;
}
fn calcv(op1: i32, op2: i32, a: i32, b: i32) -> bool {
    return calc(op1, op2, a, b);
}
fn main() -> i32 {
    for (var xv: i32 = 0 - 10; xv < 10; xv += 1) {
        for (var yv: i32 = 0 - 10; yv < 10; yv += 1) {
            for (var o1: i32 = 0; o1 < 2; o1 += 1) {
                for (var o2: i32 = 0; o2 < 6; o2 += 1) {
                    if (calc(o1, o2, xv, yv) != calcv(o1, o2, xv, yv)) {
                        abort();
                    }
                }
            }
        }
    }
    return 0;
}
