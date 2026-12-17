// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr90275-2.c
// tags: portable c89 gcc-ext
// c-note: the dg -fpermissive option is dropped: the implicit
// c-note: declarations are normalised (a is the void fn defined
// c-note: in the file). Storing the function a in a
// c-longlong pointer is done through ptr void casts inside
// c-note: unsafe. The GNU ?: omitted-middle expression is
// c-note: sequenced: the assignment runs only when the divided
// c-note: value is zero.
fn a() -> void {
    var b: ptr c_short = null;
    var c: c_short = 0 as c_short;
    var d: ptr c_longlong = null;
    unsafe {
        d = ((&a) as ptr void) as ptr c_longlong;
    }
    while (true) {
        var e: ptr c_longlong = null;
        unsafe {
            e = ((&a) as ptr void) as ptr c_longlong;
            *d = *d * ((*e) - (c as c_longlong));
            var t: c_longlong = *d / (*b as c_longlong);
            if (t == (0 as c_longlong)) {
                *b = 0 as c_short;
            }
        }
    }
}
