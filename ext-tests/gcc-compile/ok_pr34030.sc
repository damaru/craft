// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34030.c
// tags: portable c89
// c-note: the ((void *) 0) == (myvar & mask) comparison is spelled as the
// c-note: integer test (myvar & mask) == 0 in c_uint. The global myvar is
// c-note: read inside unsafe.
var myvar: i32 = 0;
fn foo(mynum: i32) -> i32 {
    var res: i32 = 0;
    unsafe {
        var mv: c_uint = myvar as c_uint;
        var mask: c_uint = (1 as c_uint) << (mynum as c_uint);
        if (((mv & mask) == 0) && (mynum > 0)) { res = 1; }
    }
    return res;
}
