// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55350.c
// tags: portable c89 gcc-ext
// c-note: __INTPTR_TYPE__ is spelled isize. The integer-to-pointer
// c-note: casts are inside unsafe; the i < x comparison is spelled
// c-note: in isize.
fn foo(x: isize, y: isize) -> void {
    var a: ptr ptr void = null;
    var i: i32 = 0;
    unsafe {
        var addr: c_ulong = (8 as c_ulong) * ((x as c_ulong) / (8 as c_ulong));
        a = addr as ptr ptr void;
        var yv: ptr void = (y as c_ulong) as ptr void;
        while ((i as isize) < x) {
            a[i as usize] = yv;
            i += 1;
        }
    }
}
