// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920428-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The K&R definition is
// c-note: normalised (q is an implicit ptr c_char, initially null;
// c-note: the return type is i32). uninitialised q becomes null. The
// c-note: pointer-to-long cast is inside unsafe.
fn x() -> i32 {
    var q: ptr c_char = null;
    var l: c_long = 0;
    unsafe {
        l = q as c_long;
    }
    var r: c_long = (l >> 8) & 255;
    return r as i32;
}
