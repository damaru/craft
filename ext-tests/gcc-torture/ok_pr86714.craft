// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86714.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy/memset/memcmp are rewritten as explicit
// c-note: byte assignments (the over-long "1234" initializer becomes
// c-note: the 3 chars '1','2','3'); void *pb = b is built in main
// c-note: inside unsafe and the memcmp is a byte compare of a copy.
extern "C" {
    fn abort() -> void;
}
const aarr: [2][3]c_char = [['1' as c_char, '2' as c_char, '3' as c_char], ['x' as c_char, 'y' as c_char, 'z' as c_char]];
var b: [6]c_char = [0, ..];
var pb: ptr void = null;
fn main() -> i32 {
    unsafe {
        pb = (&b[0]) as ptr void;
        b[0] = aarr[0][0];
        b[1] = aarr[0][1];
        b[2] = aarr[0][2];
        b[3] = aarr[1][0];
        b[4] = 'a' as c_char;
        b[5] = 'a' as c_char;
    }
    var bb: [6]c_char = [0, ..];
    unsafe {
        bb = b;
    }
    if (bb[0] != ('1' as c_char) || bb[1] != ('2' as c_char) || bb[2] != ('3' as c_char)
        || bb[3] != ('x' as c_char) || bb[4] != ('a' as c_char) || bb[5] != ('a' as c_char)) {
        abort();
    }
    var exp: [6]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, 'x' as c_char, 'a' as c_char, 'a' as c_char];
    for (var i: i32 = 0; i < 6; i += 1) {
        if (bb[i] != exp[i]) {
            abort();
        }
    }
    return 0;
}
