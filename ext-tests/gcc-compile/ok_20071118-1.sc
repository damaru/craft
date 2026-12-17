// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071118-1.c
// tags: portable c89
// c-note: the static char *m string pointer cannot be a SafeC global
// c-note: initializer, so the string is held in a const c_char array
// c-note: and its pointer is formed inside unsafe in foo. x is spelled
// c-note: c_short. z is a var parameter because the body assigns it.
// c-note: Both bar calls keep the C order; "%d" passes as a literal to
// c-note: the extern "C" bar.
const m_arr: [9]c_char = [37, 115, 37, 117, 46, 109, 115, 103, 0];
extern "C" {
    fn bar(y: i32, s: ptr const c_char) -> void;
}
fn foo(x: c_short, y: i32, var z: i32) -> void {
    var mp: ptr const c_char = null;
    unsafe {
        mp = (&m_arr[0 as usize]) as ptr const c_char;
    }
    if (x == (0 as c_short)) {
        bar(y, mp);
        z = 1;
    } else if (x == (1 as c_short)) {
        z = 0;
    }
    bar(y, mp);
    bar(z, "%d");
}
