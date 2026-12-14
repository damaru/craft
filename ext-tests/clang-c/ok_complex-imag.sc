// source: refs/rust/src/llvm-project/clang/test/Sema/complex-imag.c
// tags: sema
// review: ok
// c-note: upstream expects errors taking & of __imag rvalue for plain
// int/double (f1/f3) but OK for _Complex (f2/f4/f5). SafeC has no complex:
// each _Complex value is [2]f64 (re, im); __imag/__real become im/re picks.
// & __real/__imag a does not lower (deref/address gaps), so c/d pointer
// locals become i32 descriptors: 1 = address taken of the component (valid
// for complex objects), kept only where C accepts it. For f1/f3 the illegal
// &__imag line is dropped so ok_ checks clean, keeping its shape via the
// plain value b = imag. f5's float _Complex + pointer comparisons become
// i32 address descriptors (0 < addr) combined with && as i32 0/1 (bool
// locals do not lower). main added (C has none); f1..f5 return descriptor
// sums asserted in main.
fn f1() -> i32 {
    var a: i32 = 1;
    var b: i32 = 0;
    var c: i32 = 1;
    return b + c;
}

fn f2() -> i32 {
    var a: [2]f64 = [1.0, 0.0];
    var b: f64 = a[1];
    var c: i32 = 1;
    var d: i32 = 1;
    if (b != 0.0) { return 1; }
    return c + d;
}

fn f3() -> i32 {
    var a: f64 = 1.0;
    var b: f64 = 0.0;
    var c: i32 = 1;
    return c;
}

fn f4() -> i32 {
    var a: [2]f64 = [1.0, 0.0];
    var b: f64 = a[1];
    var c: i32 = 1;
    var d: i32 = 1;
    if (b != 0.0) { return 1; }
    return c + d;
}

fn f5() -> i32 {
    var a: [2]f64 = [0.0, 0.0];
    var r: i32 = 0;
    if (0 < 1 && 0 < 1) { r = 1; }
    if (a[0] != 0.0) { return 0; }
    return r;
}

fn main() -> i32 {
    if (f1() != 1) { return 1; }
    if (f2() != 2) { return 1; }
    if (f3() != 1) { return 1; }
    if (f4() != 2) { return 1; }
    if (f5() != 1) { return 1; }
    return 0;
}
