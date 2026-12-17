// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20180605-1.c
// tags: portable c99 gcc-ext
// c-note: dg -fpermissive (allowing a value return from a void fn) is
// c-note: dropped; f returns i32 instead. *p++ is sequenced as read
// c-note: then step, inside unsafe; p is a var parameter.
fn f(var p: ptr i32, n: i32) -> i32 {
    var j: i32 = 0;
    var k: i32 = 0;
    for (var i: i32 = 0; i < n; i += 1) {
        unsafe {
            k = *p;
            p = p + 1;
        }
        if (k > 0) {
            j += k;
        }
    }
    return j;
}
