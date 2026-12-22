// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20161124-1.c
// tags: portable c89
// c-note: the globals become var globals (volatile on e is dropped)
// c-note: read and written inside unsafe through locals. The loops
// c-note: re-read c and d each iteration, and the discarded f || e
// c-note: expression is kept as a read of e.
var a: [6]i32 = [0, ..];
var b: c_char = 0 as c_char;
var c: c_uint = 0;
var d: c_short = 0 as c_short;
var e: i32 = 0;
fn foo() -> i32 {
    var f: i32 = 0;
    while (true) {
        var cv: c_uint = 0;
        unsafe {
            cv = c;
        }
        if (!(cv <= (2 as c_uint))) {
            break;
        }
        unsafe {
            d = (3 as c_short);
        }
        while (true) {
            var dv: c_short = 0;
            unsafe {
                dv = d;
            }
            if (dv < (0 as c_short)) {
                break;
            }
            var gv: i32 = 0;
            var av: i32 = 0;
            var bv: i32 = 0;
            unsafe {
                gv = b as i32;
                av = a[dv as usize];
                bv = b as i32;
            }
            f = if ((av != 0) || (bv != 0)) { 1 } else { 0 };
            unsafe {
                d = ((d as i32) - 1) as c_short;
            }
        }
        var ev: i32 = 0;
        unsafe {
            ev = e;
        }
        if (ev != 0) {
        }
        unsafe {
            c = c + (1 as c_uint);
        }
    }
    return 0;
}
