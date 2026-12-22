// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113603.c
// tags: portable c89
// c-note: j[100][100] = {{}, {4}} is flattened to [10000]i32 with stride
// c-note: 100 (only j[b][f] is read, b < 2). do-while becomes while(true)
// c-note: with the f test before break. Var globals inside unsafe.
var a: i32 = 0;
var e: i32 = 0;
var b: c_schar = 0;
var c: ptr i32 = null;
var d: ptr c_schar = null;
var f: c_short = 0;
var g: [3]c_schar = [0, ..];
fn foo() -> ptr i32 {
    unsafe {
        for (var ii: i32 = 0; ii < 3; ii += 1) {
            g[(ii as usize)] = 2;
        }
    }
    var j: [10000]i32 = [0, ..];
    var k: ptr c_schar = null;
    unsafe {
        k = (&g[(1 as usize)]) as ptr c_schar;
        j[100] = 4;
    }
    while (true) {
        while (true) {
            var cp: ptr i32 = null;
            unsafe {
                cp = c;
            }
            if (cp != null) {
                break;
            }
            unsafe {
                return (&a) as ptr i32;
            }
        }
        unsafe {
            f = 0;
        }
        while (true) {
            unsafe {
                b = 0;
                while (b < 2) {
                    var bidx: i32 = b as i32;
                    var fidx: i32 = f as i32;
                    *c = j[(((bidx * 100) + fidx)) as usize];
                    b += 1;
                }
            }
            var ev: i32 = 0;
            unsafe {
                ev = e;
            }
            if (ev != 0) {
                unsafe {
                    d = k;
                }
            }
            unsafe {
                *k = *d;
            }
            var cv: i32 = 0;
            unsafe {
                cv = *c;
            }
            if (cv != 0) {
                break;
            }
            var fv: c_short = 0;
            unsafe {
                fv = f;
            }
            if (fv != 0) {
                break;
            }
            unsafe {
                f += 1;
            }
        }
        var fw: c_short = 0;
        unsafe {
            fw = f;
        }
        if (fw == 0) {
            break;
        }
    }
    var np: ptr i32 = null;
    return np;
}
