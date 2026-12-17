// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51247.c
// tags: portable c89
// c-note: the 1-bit bit-field s becomes a plain i32 field masked
// c-note: to 1 bit (s.s &= l on a 1-bit field keeps only bit 0).
// c-note: l is a typed u32 local (94967295 exceeds the c_uint
// c-note: literal range, E313). The || short-circuit is kept: the
// c-note: &= side effect happens only when x == 0.
struct S {
    s: i32
}
var a: i32 = 0;
fn foo(x: i32, y: i32) -> void {
    var s: S = S { s: 0 };
    s.s = if (y != 0) { 1 } else { 0 };
    while (true) {
        var l: u32 = 94967295;
        var aval: i32 = 0;
        if (x != 0) {
            aval = 1;
        } else {
            s.s = s.s & ((l as i32) & 1);
            var sr: i32 = s.s;
            aval = if (sr != 0) { 1 } else { 0 };
        }
        unsafe {
            a = aval;
        }
    }
}
