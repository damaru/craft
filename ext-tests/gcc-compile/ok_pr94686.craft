// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr94686.c
// tags: portable c89
// c-note: precedence made explicit: the C expression reads
// c-note: (b*0 >= a) & (b*0 >= a); & on the two 0/1 results
// c-note: is sequenced as a bool conjunction cast back to
// c-note: i32. The globals are read inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
fn foo() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a;
        bv = b;
    }
    var lv: bool = (bv * 0) >= av;
    var rv: bool = (bv * 0) >= av;
    var res: i32 = 0;
    if (lv && rv) {
        res = 1;
    } else {
        res = 0;
    }
    return res;
}
