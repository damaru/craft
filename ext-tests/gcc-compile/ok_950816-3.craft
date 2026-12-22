// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950816-3.c
// tags: portable c89
// c-note: the uninitialised short locals x and z are
// c-note: zero-initialised (z is never assigned in C either).
fn f() -> i32 {
    var i: i32 = 0;
    var x: c_short = 0;
    var z: c_short = 0;
    for (i = 0; i <= 1; i += 1) {
        x = i as c_short;
    }
    return (x as i32) + (z as i32);
}
