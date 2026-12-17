// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040611-1.c
// tags: portable c89 gcc-ext
// c-note: empty asm("") barrier dropped (no observable effect).
// c-note: name parameter is var because the body steps it, as in C.
fn foo(var name: ptr c_char) -> void {
    var ch: c_char = 0 as c_char;
    unsafe {
        ch = *name;
    }
    if (ch != (0 as c_char)) {
        unsafe {
            name = name + 1;
        }
    }
    unsafe {
        ch = name[0 as usize];
    }
    while (ch != (0 as c_char)) {
        unsafe {
            ch = name[0 as usize];
        }
    }
}
