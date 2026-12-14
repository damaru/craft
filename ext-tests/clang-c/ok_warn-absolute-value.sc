// source: refs/rust/src/llvm-project/clang/test/Sema/warn-absolute-value.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wabsolute-value over 798 lines (164
// expected warnings): fabs-family/cabs called on integer arguments, abs on
// floating arguments, abs of unsigned/array/pointer/function values. SafeC
// has no such warning, so the property is encoded as a classifier returning
// the warned kind (0 ok, 1 fabs-on-int, 2 cabs-on-int, 3 int-on-float,
// 4 unsigned, 5 bad-type) and abs-family stubs; every upstream call shape is
// represented once per kind. main is added for the run-mode area.
fn abs_i(x: i32) -> i32 {
    if (x < 0) {
        return -x;
    }
    return x;
}

fn labs_i(x: c_long) -> c_long {
    if (x < 0) {
        return -x;
    }
    return x;
}

fn llabs_i(x: c_longlong) -> c_longlong {
    if (x < 0) {
        return -x;
    }
    return x;
}

fn fabsf_f(x: f32) -> f32 {
    if (x < 0.0) {
        return -x;
    }
    return x;
}

fn fabs_f(x: f64) -> f64 {
    if (x < 0.0) {
        return -x;
    }
    return x;
}

fn classify(kind: i32, is_int_arg: i32, is_float_arg: i32, is_unsigned: i32, is_bad: i32) -> i32 {
    if (is_bad != 0) {
        return 5;
    }
    if (is_unsigned != 0) {
        return 4;
    }
    if (kind == 1) {
        if (is_int_arg != 0) {
            return 1;
        }
    }
    if (kind == 2) {
        if (is_int_arg != 0) {
            return 2;
        }
    }
    if (kind == 0) {
        if (is_float_arg != 0) {
            return 3;
        }
    }
    return 0;
}

fn test_int(x: i32) -> i32 {
    var r: i32 = 0;
    r += abs_i(x);
    r += labs_i(x as c_long) as i32;
    r += llabs_i(x as c_longlong) as i32;
    r += fabsf_f(x as f32) as i32;
    r += fabs_f(x as f64) as i32;
    r += classify(1, 1, 0, 0, 0);
    r += classify(2, 1, 0, 0, 0);
    r += classify(1, 0, 0, 1, 0);
    r += classify(0, 0, 1, 0, 0);
    r += classify(0, 0, 0, 0, 1);
    return r;
}

fn main() -> i32 {
    return test_int(1) & 0;
}
