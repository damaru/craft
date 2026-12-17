// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59803.c
// tags: portable c89 gcc-ext
// c-note: the __noreturn__ attribute on baz is dropped. The
// c-note: extern struct A a is given storage as a var global
// c-note: (extern data declarations are not accepted); static f
// c-note: becomes a var global. All global and field accesses are
// c-note: sequenced inside unsafe, re-reading the globals for the
// c-note: comparisons as in C.
struct A {
    g: i32,
    h: i32
}
struct B {
    i: c_uchar,
    j: c_uchar,
    k: c_uchar,
    l: c_uchar,
    m: c_uchar
}
var a: A = A { g: 0, h: 0 };
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
extern "C" {
    fn baz() -> void;
}
fn foo() -> void {
    unsafe {
        f = 1;
    }
}
fn bar(x: ptr B) -> void {
    var ev: i32 = 0;
    var cv: i32 = 0;
    var dv: i32 = 0;
    var ah: i32 = 0;
    var fv: i32 = 0;
    unsafe {
        ev = e;
        cv = c;
        dv = d;
        ah = a.h;
        fv = f;
        (*x).i = ev as c_uchar;
        (*x).k = cv as c_uchar;
        (*x).l = dv as c_uchar;
        (*x).j = ah as c_uchar;
        (*x).m = fv as c_uchar;
    }
    var xi: c_uchar = 0;
    var ev2: i32 = 0;
    unsafe {
        xi = (*x).i;
        ev2 = e;
    }
    if ((xi as i32) != ev2) {
        baz();
    }
    var xk: c_uchar = 0;
    var cv2: i32 = 0;
    unsafe {
        xk = (*x).k;
        cv2 = c;
    }
    if ((xk as i32) != cv2) {
        baz();
    }
    var xj: c_uchar = 0;
    var ah2: i32 = 0;
    unsafe {
        xj = (*x).j;
        ah2 = a.h;
    }
    if ((xj as i32) != ah2) {
        baz();
    }
}
