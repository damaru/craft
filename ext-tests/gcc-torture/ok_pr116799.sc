// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr116799.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strlen becomes a manual length loop in unsafe; pointer
// c-note: arithmetic, ordering and differences are sequenced inside unsafe
// c-note: blocks through local ptr copies; the var global l is set in main
// c-note: inside unsafe; noipa dropped.
extern "C" {
    fn abort() -> void;
}
var gl: ptr const c_char = null;
fn foo(x: ptr const c_char, y: ptr const c_char, z: i32) -> void {
    var xp: ptr const c_char = x;
    var yp: ptr const c_char = y;
    var bad: bool = false;
    unsafe {
        var lp: ptr const c_char = gl;
        var l1: ptr const c_char = lp + 1;
        bad = (xp != l1) || (yp != xp) || (z != 0);
    }
    if (bad) {
        abort();
    }
}
fn bar(x: ptr const c_char, v: ptr c_char) -> void {
    var xp: ptr const c_char = x;
    var vp: ptr c_char = v;
    var len: usize = 0;
    unsafe {
        var tp: ptr const c_char = xp;
        var done: bool = false;
        while (!done) {
            if (*tp == (0 as c_char)) {
                done = true;
            } else {
                tp = tp + 1;
                len += 1;
            }
        }
    }
    var wp: ptr const c_char = null;
    unsafe {
        wp = xp + len;
    }
    var cont: bool = true;
    while (cont) {
        var cc: bool = false;
        unsafe {
            cc = ((*xp) == ('*' as c_char)) && (xp < (wp - 1));
        }
        if (cc) {
            unsafe {
                xp = xp + 1;
            }
        } else {
            cont = false;
        }
    }
    var yp: ptr const c_char = null;
    unsafe {
        yp = wp - 1;
    }
    var z: i32 = 1;
    var yge: bool = false;
    unsafe {
        yge = yp >= xp;
    }
    if (yge) {
        var cont2: bool = true;
        while (cont2) {
            var cc2: bool = false;
            unsafe {
                var diff: usize = (yp as usize) - (xp as usize);
                cc2 = (diff > (0 as usize)) && ((*yp) == ('*' as c_char));
            }
            if (cc2) {
                unsafe {
                    yp = yp - 1;
                }
            } else {
                cont2 = false;
            }
        }
        z = 0;
    }
    var iv: i32 = 0;
    if (z != 0) {
        unsafe {
            vp[iv] = 'a' as c_char;
        }
        iv += 1;
    }
    unsafe {
        vp[iv] = 'b' as c_char;
    }
    foo(xp, yp, z);
}
fn main() -> i32 {
    var sarr: [3]c_char = ['*' as c_char, '*' as c_char, 0];
    var varr: [2]c_char = [0, 0];
    unsafe {
        gl = (&sarr[0]) as ptr const c_char;
    }
    bar((&sarr[0]) as ptr const c_char, (&varr[0]) as ptr c_char);
    return 0;
}
