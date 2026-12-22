// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49220.c
// tags: portable c89
// c-note: func3 has an empty body in C (falls off the end);
// c-note: return 0 is added. Reads of the var global array and
// c-note: *arg are inside unsafe.
var array: [2]i32 = [0, ..];
fn func1(b: i32) -> i32 {
    return b;
}
fn func2(a: i32, b: i32) -> i32 {
    var r: i32 = if (b == 0) { a } else { b };
    return r;
}
fn func3(a: i32) -> i32 {
    return 0;
}
fn func4(arg: ptr i32) -> ptr i32 {
    var a0: i32 = 0;
    var aval: i32 = 0;
    unsafe {
        a0 = array[0];
        aval = *arg;
    }
    var f3r: i32 = func3(a0);
    var f2r: i32 = func2(f3r, aval);
    var r: i32 = func1(f2r | a0);
    var rp: ptr i32 = null;
    unsafe {
        *arg = r;
        rp = (&array[1]) as ptr i32;
    }
    return rp;
}
