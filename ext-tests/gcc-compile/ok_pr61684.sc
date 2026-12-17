// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr61684.c
// tags: portable c89
var a: i32 = 0;
var c: i32 = 0;
var b: ptr i32 = null;
var d: c_short = 0;
var e: ptr ptr c_short = null;
fn foo() -> void {
    while (true) {
        var cv: i32 = 0;
        unsafe {
            cv = c;
            if (!(cv < 1)) {
                break;
            }
            c = c + 1;
        }
    }
    unsafe {
        *e = (&d) as ptr c_short;
    }
    var d1: i32 = 0;
    var tmp: i32 = 0;
    unsafe {
        d1 = d as i32;
        tmp = (((c != 0) && (1 != 0)) as i32) & *b;
    }
    unsafe {
        a = ((d1 != 0) && (tmp != 0)) as i32;
    }
}
