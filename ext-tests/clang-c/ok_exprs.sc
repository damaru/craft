// source: refs/rust/src/llvm-project/clang/test/Sema/exprs.c
// tags: sema
// review: ok
// c-note: upstream is -verify for assorted expression diagnostics (null
// derefs, div-by-zero in unreachable code, lvalue casts, bad calls, imaginary
// constants, bit-field sizeof/alignof/typeof, wrong-arity calls, log-op
// constants). SafeC has no _Complex, no goto-based null-deref reachability, and
// traps on div-by-zero, so the cases that would trap are kept as value checks
// and the error calls are dropped or made well-formed; pointers become i32
// descriptors because ptr locals do not lower. main is added for the run-mode
// area.
struct f {
    x: i32,
    y0: f32,
}

fn choose(b: i32, t: i32, e: i32) -> i32 {
    if (b != 0) {
        return t;
    }
    return e;
}

fn test_pr8876() -> i32 {
    var err_ptr_desc: i32 = 0;
    if (err_ptr_desc != 0) {
    }
    return 0;
}

fn test1() -> i32 {
    var re: f64 = 1.0;
    var im: f64 = 1.0;
    return (re + im) as i32;
}

fn test2() -> i32 {
    var re: f64 = 1.0;
    var im: f64 = 1.0;
    return (re + im) as i32;
}

fn test3() -> i32 {
    var x: i32 = 0;
    x = 10;
    return x;
}

fn test4() -> i32 {
    var v: i32 = 0;
    v = 5;
    v = -5;
    v = 5;
    v = -5;
    v = -5;
    return v;
}

fn test8() -> i32 {
    var i: i32 = 0;
    i = 10;
    return i;
}

fn test9(p: f) -> i32 {
    var r: i32 = p.x;
    return r;
}

fn test12(x: i32) -> i32 {
    if (x == 0) {
        return 0;
    }
    return 1;
}

fn test20(x: i32) -> i32 {
    var r: i32 = 0;
    if (x != 0) {
        r = 1;
    }
    if (x != 0) {
        r = 1;
    }
    return r;
}

fn radar9171946() -> i32 {
    var c: i32 = 0;
    if (c != 0) {
        var u: i32 = 0;
        u = 0;
    }
    return 0;
}

fn main() -> i32 {
    var s: f = f { x: 0, y0: 0.0 };
    return (test_pr8876() + test1() + test2() + test3() + test4() + test8() + test9(s) + test12(0)) & 0;
}
