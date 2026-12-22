// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45876.c
// tags: portable c89
// c-note: the nested casts and mask are sequenced through c_uint and
// c-note: c_short temps with explicit conversions, preserving the
// c-note: ((short)(((unsigned)i >> 1) & 16383) + x) & 16383 shape.
fn foo(x: c_uint) -> c_uint {
    var i: c_short = 0;
    var ui: c_uint = i as c_uint;
    var shifted: c_uint = (ui >> 1) & 16383;
    var sum: c_uint = shifted + x;
    var casted: c_short = sum as c_short;
    var masked: c_short = casted & (16383 as c_short);
    i = masked;
    return i as c_uint;
}
