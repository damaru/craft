// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69102.c
// tags: portable c89
// c-note: The dg scheduling and fpic options have no check-mode effect and
// c-note: are dropped. **q is read inside unsafe into an i32 and matched on
// c-note: numeric codes. &p is formed through a local pointer assigned
// c-note: inside unsafe.
extern "C" {
    fn bar(ch: c_uint) -> void;
}
fn foo() -> void {
    var buf: [1]c_char = [3 as c_char];
    var p: ptr c_char = (&buf[0]) as ptr c_char;
    var q: ptr ptr c_char = null;
    unsafe {
        q = (&p) as ptr ptr c_char;
    }
    var ch: c_uint = 0 as c_uint;
    var sw: i32 = 0;
    unsafe {
        sw = **q as i32;
    }
    match (sw) {
        1 => {
            ch = 5 as c_uint;
        }
        2 => {
            ch = 4 as c_uint;
        }
        3 => {
            ch = 3 as c_uint;
        }
        4 => {
            ch = 2 as c_uint;
        }
        5 => {
            ch = 1 as c_uint;
        }
        default => {
            ch = 0 as c_uint;
        }
    }
    bar(ch);
}
