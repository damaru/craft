// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080812-1.c
// tags: portable c89
// c-note: signed char is spelled c_schar. y is a var parameter (the
// c-note: loop decrements it). The ternary e < 0 ? -e : e and the
// c-note: bool assignment c = d < 75 are sequenced as if/else. Array
// c-note: pointers for bar are formed from (&a[0]) as in the house
// c-note: style; bar(b) is called before bar(a) as in C.
extern "C" {
    fn bar(p: ptr c_schar) -> void;
}
fn foo(x: i32, var y: i32) -> void {
    var a: [123]c_schar = [0, ..];
    var b: [123]c_schar = [0, ..];
    var c1: c_schar = 0;
    for (var i: i32 = 0; i < 123; i += 1) {
        var e: i32 = y - x;
        var d: i32 = 0;
        if (e < 0) {
            d = -e;
        } else {
            d = e;
        }
        if (d < 75) {
            c1 = 1;
        } else {
            c1 = 0;
        }
        a[y as usize] = c1;
        b[y as usize] = c1;
        y -= 1;
    }
    bar((&b[0 as usize]) as ptr c_schar);
    bar((&a[0 as usize]) as ptr c_schar);
}
