// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53519.c
// tags: portable c89
// c-note: var-global reads are inside unsafe; !6L <= ~f is sequenced
// c-note: in c_long; 65535 ^ b passes through c_short for foo.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
fn foo(x: c_short) -> c_short {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    return if (av == 0) { x } else { 0 as c_short };
}
fn bar(x: i32, y: i32) -> c_short {
    return (x + y) as c_short;
}
fn baz() -> void {
    var ev: i32 = 0;
    unsafe {
        ev = e;
    }
    if (ev == 0) {
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        var f: c_short = foo(((65535 ^ bv)) as c_short);
        var lhs: i32 = if ((0 as c_long) <= ((~(f as i32)) as c_long)) { 1 } else { 0 };
        var ev2: i32 = 0;
        unsafe {
            ev2 = e;
        }
        var cv: i32 = 0;
        unsafe {
            cv = c;
        }
        if ((bar(lhs, ~ev2) as i32) == cv) {
            unsafe {
                d = 0;
            }
        }
    }
}
