// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59322.c
// tags: portable c89
// c-note: accesses to the globals a, b, c and d are sequenced
// c-note: inside unsafe; the for headers over globals become
// c-note: while loops that reload the global each iteration.
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var c: c_short = 0;
fn foo() -> i32 {
    unsafe {
        b = 0;
    }
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    while (bv != 0) {
        unsafe {
            c = 18;
        }
        var cv: c_short = 0;
        unsafe {
            cv = c;
        }
        while (cv < (10 as c_short)) {
            unsafe {
                d = cv as i32;
            }
            var dv: i32 = 0;
            unsafe {
                dv = d;
            }
            if (dv != 0) {
                return 0;
            }
            unsafe {
                c = (c + (1 as c_short));
                cv = c;
            }
        }
        unsafe {
            b = a;
            bv = b;
        }
    }
    return 0;
}
