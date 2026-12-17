// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920821-2.c
// tags: portable c89
// c-note: the anonymous structs are named t1 and anon_s. y.x=*x and
// c-note: y.y=*x are sequenced from a single read of x[0]; all global
// c-note: accesses are inside unsafe.
struct t1 {
    p: [25]i32
}
struct anon_s {
    x: t1,
    y: t1
}
var y: anon_s = anon_s { x: t1 { p: [0, ..] }, y: t1 { p: [0, ..] } };
var x: [1]t1 = [t1 { p: [0, ..] }];
fn f() -> void {
    unsafe {
        var xv: t1 = x[0];
        y.x = xv;
        y.y = xv;
    }
}
