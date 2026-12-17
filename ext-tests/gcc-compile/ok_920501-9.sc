// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-9.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised: a is unsigned (c_uint, var since
// c-note: it is assigned). The large literal goes through an i32 local
// c-note: (E313 in a c_uint context); converting back to short truncates.
fn x(var a: c_uint) -> c_short {
    var t: i32 = 32987799;
    a = t as c_uint;
    return a as c_short;
}
