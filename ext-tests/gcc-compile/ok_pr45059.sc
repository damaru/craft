// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45059.c
// tags: portable c89
// c-note: typedef T is c_uint. The static globals a/b/c are defined
// c-note: here as vars (a renamed a1); b[0] = {(unsigned)-1} is spelled
// c-note: (0 as c_uint) - 1 (large literal avoidance). bar reads and
// c-note: writes the globals inside unsafe, with the signed-char
// c-note: operand converted to c_uint as unsigned comparison requires.
extern "C" {
    fn foo(p: ptr c_schar, v: c_int) -> void;
}
type T = c_uint;
var a1: c_schar = 0;
var b_arr: [1]T = [(0 as c_uint) - (1 as c_uint)];
var c_glob: c_uchar = 0;
fn bar(v: c_short) -> c_short {
    unsafe {
        if ((a1 as c_uint) < b_arr[0 as usize]) {
            c_glob = c_glob | (1 as c_uchar);
        }
    }
    return 0;
}
fn main() -> i32 {
    var e: ptr c_schar = null;
    var cv: c_uchar = 0;
    unsafe {
        e = (&a1) as ptr c_schar;
        cv = c_glob;
    }
    foo(e, (bar(bar(cv as c_short))) as c_int);
    return 0;
}
