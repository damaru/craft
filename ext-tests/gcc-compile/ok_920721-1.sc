// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920721-1.c
// tags: portable c89
// c-note: typedef struct T kept as struct T. x is uninitialised in C
// c-note: and zero-initialised here. The comma expression in the if
// c-note: branch is sequenced into two statements. The global table
// c-note: read is inside unsafe.
struct T {
    ttype: c_short,
    s: f32
}
var t: [8][8]c_short = [[0, 0, 0, 0, 0, 0, 0, 0], ..];
fn f(t2: T, t1: T) -> T {
    var x: T = T { ttype: 0, s: 0.0 };
    if (t1.ttype == 1) {
        unsafe {
            x.ttype = t[t2.ttype][t1.ttype];
        }
        x.s = 1.0;
    }
    return x;
}
