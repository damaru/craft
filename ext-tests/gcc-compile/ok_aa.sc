// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/aa.c
// tags: portable c89 needs-cpp
// c-note: the w/c macros become consts; the mask arithmetic is typed
// c-note: c_uint and the comparison result is cast back to i32.
const w: i32 = 20;
const c: i32 = 1;
fn foo(a: c_uint) -> i32 {
    var mask: c_uint = ((1 as c_uint) << w) - (1 as c_uint);
    var shifted: c_uint = (a & mask) << c;
    var pos: bool = shifted > (0 as c_uint);
    return pos as i32;
}
