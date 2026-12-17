// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010326-1.c
// tags: portable c89
// c-note: the anonymous local struct is named anon_sf at item level;
// c-note: globals d/e/f are read inside unsafe.
var d: f32 = 0.0;
var e: i32 = 0;
var f: i32 = 0;
struct anon_sf {
    u: f32,
    v: f32,
}
fn foo() -> void {
    var a2: anon_sf = anon_sf { u: 0.0, v: 0.0 };
    var b: f32 = 0.0;
    var c1: i32 = 0;
    unsafe {
        c1 = e;
        if (c1 == 0) {
            c1 = f;
        }
        b = d;
    }
    if (a2.v < b) {
        a2.v = b;
    }
}