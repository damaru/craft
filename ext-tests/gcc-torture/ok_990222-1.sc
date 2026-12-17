// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990222-1.c
// tags: portable c89 needs-libc
// c-note: char is c_char; the global line array accesses and the
// c-note: pre-decrement/increment pointer walk are in unsafe, with
// c-note: global line renamed line_g (line is a prelude name);
// c-note: (*--ptr += 1) sequenced as decrement, increment through the
// c-note: pointer, then test.
var line_g: [4]c_char = ['1' as c_char, '9' as c_char, '9' as c_char, 0];
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var p: ptr c_char = null;
    var c0: c_char = 0;
    var c1: c_char = 0;
    var c2: c_char = 0;
    unsafe {
        p = ((&line_g[0]) as ptr c_char) + 3;
        while (true) {
            p = p - 1;
            *p = ((*p as i32) + 1) as c_char;
            if (!((*p) > ('9' as c_char))) {
                break;
            }
            *p = '0' as c_char;
        }
        c0 = line_g[0];
        c1 = line_g[1];
        c2 = line_g[2];
    }
    if (c0 != ('2' as c_char) || c1 != ('0' as c_char) || c2 != ('0' as c_char)) {
        abort();
    }
    return 0;
}
