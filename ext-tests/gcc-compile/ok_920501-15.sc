// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-15.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definition normalised to a
// c-note: typed f64 parameter. The uninitialised i becomes 0. The
// c-note: ternary is sequenced with if/else.
fn x(a: f64) -> i32 {
    var i: i32 = 0;
    var t: i32 = 0;
    if ((i as f64) > a) {
        t = i;
    } else {
        t = i + 1;
    }
    return t;
}
