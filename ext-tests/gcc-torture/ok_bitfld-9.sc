// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-9.c
// tags: portable c89 needs-libc gcc-ext
// c-note: 1-bit fields become plain c_uchar fields (only 0/1 are stored).
// c-note: The __noipa__ attribute is dropped and __builtin_abort becomes
// c-note: abort; the unused global button is dropped.

extern "C" {
    fn abort() -> void;
}
struct mouse_s { left: c_uchar, right: c_uchar, middle: c_uchar }
fn fct(nb: mouse_s) -> c_char {
    var l: c_char = nb.left as c_char;
    var r: c_char = nb.right as c_char;
    var m: c_char = nb.middle as c_char;
    if (l != (0 as c_char) && r != (0 as c_char) && m != (0 as c_char)) {
        return 1 as c_char;
    }
    return 0 as c_char;
}
fn main() -> i32 {
    var nb: mouse_s = mouse_s { left: 0 as c_uchar, right: 0 as c_uchar, middle: 0 as c_uchar };
    nb.left = (1 as c_uchar);
    nb.middle = (1 as c_uchar);
    nb.right = (1 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (0 as c_uchar);
    nb.middle = (1 as c_uchar);
    nb.right = (1 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (1 as c_uchar);
    nb.middle = (0 as c_uchar);
    nb.right = (1 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (1 as c_uchar);
    nb.middle = (1 as c_uchar);
    nb.right = (0 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (1 as c_uchar);
    nb.middle = (0 as c_uchar);
    nb.right = (0 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (0 as c_uchar);
    nb.middle = (1 as c_uchar);
    nb.right = (0 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (0 as c_uchar);
    nb.middle = (0 as c_uchar);
    nb.right = (1 as c_uchar);
    if (fct(nb) == (0 as c_char)) {
        abort();
    }
    nb.left = (0 as c_uchar);
    nb.middle = (0 as c_uchar);
    nb.right = (0 as c_uchar);
    if (fct(nb) != (0 as c_char)) {
        abort();
    }
    return 0;
}
