// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110251.c
// tags: portable c89
// c-note: foo and bar fall off the end in C; a return 0 is added.
// c-note: 'a' is written as its code 97 in the i32 comparison.
// c-note: Loops over the globals reload them in unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: c_schar = 0;
fn foo(e: i32) -> i32 {
    if (e >= 97) {
        return e;
    }
    return 0;
}
fn bar(e: c_ushort) -> i32 {
    var ev: c_ushort = e;
    while (ev != (0 as c_ushort)) {
        var av: i32 = 0;
        unsafe {
            av = a;
            a = av + 1;
        }
        var m: i32 = (ev as i32) - 1;
        ev = ((ev as i32) & m) as c_ushort;
    }
    return 0;
}
fn baz() -> void {
    while (true) {
        var cv: c_schar = 0;
        unsafe {
            cv = c;
        }
        if (!((cv as i32) < 1)) {
            break;
        }
    }
    while (true) {
        var cv2: c_schar = 0;
        unsafe {
            cv2 = c;
        }
        var arg: c_ushort = ((cv2 as i32) - 1) as c_ushort;
        var cond: i32 = bar(arg);
        if (cond == 0) {
            break;
        }
        var fv: i32 = foo(cv2 as i32);
        unsafe {
            b = fv;
        }
    }
}
