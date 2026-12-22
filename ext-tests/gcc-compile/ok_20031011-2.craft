// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031011-2.c
// tags: portable c89
// c-note: buf is a var global; each iteration loads its address
// c-note: in unsafe and op - buf + 1 is sequenced through usize
// c-note: casts in unsafe.
var buf: [512]c_char = [0, ..];
extern "C" {
    fn f() -> i32;
    fn g(x: i32) -> i32;
}
fn h(l: i32) -> void {
    while (l != 0) {
        var op: ptr c_char = null;
        unsafe {
            op = (&buf[0]) as ptr c_char;
        }
        if (f() == 0) {
            break;
        }
        var arg: i32 = 0;
        unsafe {
            var base: ptr c_char = (&buf[0]) as ptr c_char;
            arg = (((op as usize) - (base as usize)) + 1) as i32;
        }
        if (g(arg) != 0) {
            break;
        }
    }
}
