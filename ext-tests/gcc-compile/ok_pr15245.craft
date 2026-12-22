// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr15245.c
// tags: portable c89
// c-note: x > (char *)1 is sequenced through usize casts inside
// c-note: unsafe; (char *)1 is formed the same way. flag is a var
// c-note: parameter because the body ORs into it.
fn f(x: ptr c_char, var flag: i32) -> ptr c_char {
    var ret: ptr c_char = null;
    var cond: bool = false;
    unsafe {
        cond = (x as usize) > 1;
    }
    if (cond) {
        if (x != null) {
            return null;
        }
    } else {
        if ((flag & 1) != 0) {
            unsafe {
                ret = (1 as usize) as ptr c_char;
            }
        }
        flag = flag | 2;
    }
    return ret;
}
