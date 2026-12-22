// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050721-1.c
// tags: portable c89 gcc-ext
// c-note: the forward struct S1 declaration is dropped (the full
// c-note: definition follows); inline becomes plain fn; the
// c-note: extern globals f, n, bp1, bp2 become defined var globals
// c-note: (extern var declarations are not available); func1's
// c-note: parameter f is renamed fflag so it does not shadow the
// c-note: global f. Ternaries become if/else assignments.
struct S1 {
    next: ptr S1,
    x: f32
}
struct S2 { y: f32 }
var f_glob: i32 = 0;
var n_glob: f32 = 0.0;
var bp1: ptr S1 = null;
var bp2: ptr S2 = null;
extern "C" {
    fn func_ex1(a: f32) -> i32;
}
fn func1(fflag: i32, p2: ptr S2) -> f32 {
    var a: f32 = 0.0;
    unsafe {
        if (fflag != 0) {
            if (n_glob >= (*p2).y) {
                a = n_glob;
            } else {
                a = (*p2).y;
            }
        } else {
            a = n_glob;
        }
    }
    return a;
}
fn func2(p1: ptr S1, p2: ptr S2) -> f32 {
    var a: f32 = 0.0;
    var b: f32 = 0.0;
    var use_f1: bool = false;
    unsafe {
        use_f1 = n_glob <= 1.0;
    }
    if (use_f1) {
        var fv: i32 = 0;
        unsafe {
            fv = f_glob;
        }
        b = func1(fv, p2);
    } else {
        unsafe {
            if (n_glob <= (*p1).x) {
                a = 0.0;
            } else {
                a = (*p1).x;
            }
            if (a >= (*p2).y) {
                b = a;
            } else {
                b = (*p2).y;
            }
        }
    }
    return b;
}
fn func3(p: ptr S1) -> void {
    var a: f32 = 0.0;
    var fv: i32 = 0;
    var q1: ptr S1 = null;
    var q2: ptr S2 = null;
    unsafe {
        fv = f_glob;
        q1 = bp1;
        q2 = bp2;
    }
    if (fv != 0) {
        a = func2(q1, q2);
    }
    if (func_ex1(a) != 0) {
        unsafe {
            bp1 = p;
        }
    }
}
