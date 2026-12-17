// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr20583.c
// tags: portable c89
// c-note: const char *p / const char **q spelled ptr const c_char and
// c-note: ptr ptr const c_char. The switch scrutinee **q is widened to
// c-note: i32 inside unsafe and matched on numeric codes.
extern "C" {
    fn bar(ch: c_uint) -> void;
}
fn foo() -> void {
    var buf: [1]c_char = [3 as c_char];
    var p: ptr const c_char = (&buf[0]) as ptr const c_char;
    var q: ptr ptr const c_char = (&p) as ptr ptr const c_char;
    var ch: c_uint = 0;
    var v: i32 = 0;
    unsafe {
        v = (**q) as i32;
    }
    match (v) {
        1 => { ch = 5; }
        2 => { ch = 4; }
        3 => { ch = 3; }
        4 => { ch = 2; }
        5 => { ch = 1; }
        default => { ch = 0; }
    }
    bar(ch);
}
