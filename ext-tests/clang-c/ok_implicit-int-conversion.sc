// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-int-conversion.c
// tags: sema
// review: fixed a = b as c_char is spelled and checked in main
// c-note: upstream is -verify over four RUN lines flipping -Wconversion /
// -Wimplicit-int-conversion and -DSMALL/-DBIG between char/int and
// float/double; SafeC has implicit conversions nowhere, so the int config
// (SMALL=char, BIG=int) is kept once: the implicit `a = b` becomes the
// explicit `a = b as c_char` (it lowers on master; a literal cast would be
// E314). The float config is the same statement with f64 as f32. main is
// added (the C test has none) and calls both.
fn f() -> i32 {
    var a: c_char = 0;
    var b: i32 = 7;
    a = b as c_char;
    return a as i32;
}

fn f_float() -> i32 {
    var a: f32 = 0.0;
    var b: f64 = 0.0;
    a = b as f32;
    if (a == 0.0) {
        return 0;
    }
    return 1;
}

fn main() -> i32 {
    if (f() != 7) { return 1; }
    return f_float();
}
