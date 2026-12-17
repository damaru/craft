// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990801-2.c
// tags: portable c89
// c-note: extern char* p becomes a defined var global p_ext (extern
// c-note: data has no SafeC form); the assignment in the while
// c-note: condition is sequenced explicitly.
var p_ext: ptr c_char = null;
fn f() -> void {
    var ch: i32 = 0;
    while (true) {
        ch = 0;
        if ((ch == 0) || (ch == 2)) {
            break;
        }
        unsafe {
            *p_ext = 0 as c_char;
        }
    }
}
