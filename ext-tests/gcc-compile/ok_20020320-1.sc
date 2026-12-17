// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020320-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_expect (a, 0) is rewritten as the plain test a
// c-note: (the builtin only adds a prediction hint). The static locals
// c-note: p (initialised to x) and a become var globals p_g/a_g; p_g is
// c-note: (re)initialised from x at the top of foo inside unsafe. The
// c-note: extern array x[] becomes a var global [1]Tfn. Dereferencing
// c-note: and stepping p_g are inside unsafe. Stepping goes through
// c-note: ptr c_uchar by sizeof (Tfn) bytes: arithmetic on a ptr to a
// c-note: function type is rejected (E300, pointee size unknown).
type Tfn = () -> void;
var x: [1]Tfn = [null];
var p_g: ptr Tfn = null;
var a_g: bool = false;
fn foo() -> void {
    unsafe {
        p_g = (&x[0]) as ptr Tfn;
    }
    var av: bool = false;
    unsafe {
        av = a_g;
    }
    if (av) {
        return;
    }
    while (true) {
        var f: Tfn = null;
        unsafe {
            f = *p_g;
        }
        if (f == null) {
            break;
        }
        unsafe {
            var pb: ptr c_uchar = p_g as ptr c_uchar;
            pb = pb + sizeof(Tfn);
            p_g = pb as ptr Tfn;
        }
        f();
    }
    unsafe {
        a_g = true;
    }
}
