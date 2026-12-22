// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97141.c
// tags: portable c89
// c-note: short results convert explicitly to c_short and
// c-note: back to i32 for the int global; global accesses
// c-note: are inside unsafe and the for loop is a while loop.
var a: i32 = 0;
var b: c_short = 0 as c_short;
var c: c_short = 0 as c_short;
fn d(e: c_short, f: c_short) -> c_short {
    return ((e as i32) + (f as i32)) as c_short;
}
fn g() -> void {
    unsafe {
        a = -9;
    }
    while (true) {
        var av: i32 = 0;
        unsafe {
            av = a;
        }
        if (av == 51) {
            break;
        }
        unsafe {
            b = b | c;
            var nv: c_short = d(a as c_short, 5 as c_short);
            a = nv as i32;
        }
    }
}
