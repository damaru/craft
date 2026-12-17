// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mregtst.c
// tags: portable c89
// c-note: K&R definition normalised; a is a var parameter (the
// c-note: body increments it) and new is renamed newv. The p[i]
// c-note: read is inside unsafe.
fn foo(var a: i32, p: ptr i32) -> i32 {
    var old: i32 = 0;
    var newv: i32 = 0;
    for (var i: i32 = 1; i < 100; i += 1) {
        var nv: i32 = 0;
        unsafe {
            nv = p[i as usize];
        }
        newv = nv;
        if (newv < old) {
            a += 1;
        }
        old = newv;
        if (old == 0) {
            return 0;
        }
    }
    return a;
}
