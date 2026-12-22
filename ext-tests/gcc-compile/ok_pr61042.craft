// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr61042.c
// tags: portable c89
// c-note: accesses to the globals a, b, c, d and f are sequenced
// c-note: inside unsafe. The c[f] && (d = a) value is sequenced:
// c[f] is read first, and only when it is nonzero is a read,
// c-note: stored to d, and its truth value stored to c[0], as
// c-note: the C short-circuit requires.
var a: i32 = 0;
var b: i32 = 0;
var c: [1]i32 = [0];
var d: i32 = 0;
var f: i32 = 0;
fn foo() -> void {
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    while (bv != 0) {
        var fv: i32 = 0;
        var cv: i32 = 0;
        unsafe {
            fv = f;
            cv = c[fv as usize];
        }
        var res: i32 = 0;
        if (cv != 0) {
            var av: i32 = 0;
            unsafe {
                av = a;
                d = av;
            }
            if (av != 0) {
                res = 1;
            }
        }
        unsafe {
            c[0] = res;
            b += 1;
            bv = b;
        }
    }
}
