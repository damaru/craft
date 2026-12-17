// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110271.c
// tags: portable c99 needs-cpp
// c-note: __PTRDIFF_TYPE__ becomes c_long. The globals a..e are
// c-note: mirrored in locals across the loop and stored back at
// c-note: the end (they are only written by foo). In bar the local
// c-note: x copies itself uninitialised in C; it is null here.
var a: c_uint = 0;
var b: c_uint = 0;
var c: c_uint = 0;
var d: c_uint = 0;
var e: c_uint = 0;
fn foo(x: ptr c_uint, y: i32, z: ptr c_uint) -> void {
    var av: c_uint = 0;
    var bv: c_uint = 0;
    var cv: c_uint = 0;
    var dv: c_uint = 0;
    var ev: c_uint = 0;
    unsafe {
        av = a;
        bv = b;
        cv = c;
        dv = d;
        ev = e;
    }
    var xv: c_long = 0;
    unsafe {
        xv = x as c_long;
    }
    for (var i: i32 = 0; i < y; i += 1) {
        bv = bv + dv;
        var lt1: bool = bv < dv;
        av = av + ((lt1 as i32) as c_uint);
        var cnew: c_uint = 0;
        if (xv > (3 as c_long)) {
            cnew = (1 as c_uint);
        } else {
            cnew = (0 as c_uint);
        }
        cv = cnew;
        av = av + cv;
        var z1: c_uint = 0;
        unsafe {
            z1 = z[1];
        }
        var lt2: bool = av < cv;
        dv = z1 + ((lt2 as i32) as c_uint);
        av = av + ev;
        var lt3: bool = av < ev;
        dv = dv + ((lt3 as i32) as c_uint);
    }
    unsafe {
        a = av;
        b = bv;
        c = cv;
        d = dv;
        e = ev;
    }
}
fn bar(z: ptr c_uint) -> void {
    var x: ptr c_uint = null;
    foo(x, 9, z);
}
