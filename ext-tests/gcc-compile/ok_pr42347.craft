// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42347.c
// tags: portable c89 gcc-ext
// c-note: __builtin_unreachable() in the default arm is dropped (that
// c-note: path is UB in C); the default arm is empty. The switch on
// c-note: c_long y matches on i32 (all case values fit; the match is
// c-note: on the low 32 bits as written).
fn foo(x: c_long, y: c_long) -> c_long {
    var r: c_long = x & y;
    var yc: i32 = y as i32;
    match (yc) {
        63 => {
            r = r >> (0 as c_long);
        }
        4032 => {
            r = r >> (6 as c_long);
        }
        258048 => {
            r = r >> (12 as c_long);
        }
        16515072 => {
            r = r >> (18 as c_long);
        }
        default => {
        }
    }
    return r;
}
