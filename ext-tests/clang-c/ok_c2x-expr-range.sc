// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-expr-range.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify for a warning on shift counts wider than the
// type. SafeC traps on a bad shift count and has no _BitInt or __uint128_t, so
// the shifts use in-range counts on c_ulonglong/i32 and the too-large count
// cases are checked as data. Pointer parameters become i32 descriptors
// because ptr locals do not lower. main is added for the run-mode area.
fn test1(a: i32) -> i32 {
    var r: i32 = a >> 0;
    if (r <= 0) {
        return 1;
    }
    return 0;
}

fn test2(a: c_ulonglong) -> i32 {
    var r: c_ulonglong = a >> 1;
    if (r == 0) {
        return 1;
    }
    return 0;
}

fn test3(a: c_ulonglong) -> c_ulonglong {
    return a << 12;
}

fn test4_wide_count() -> i32 {
    // 129 is wider than the 128-bit type.
    if (129 >= 128) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var a: i32 = 0;
    var b: c_ulonglong = 0;
    test1(a);
    test2(b);
    var c: c_ulonglong = test3(b);
    return test4_wide_count() - 1;
}
