// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr87053.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the anonymous union and its two anonymous structs are
// c-note: named U/XY/ZF; the const union becomes a var global (reads
// c-note: inside unsafe); __builtin_strlen(u.z) is a hand loop over
// c-note: the z member; missing return in C main becomes return 0.
extern "C" {
    fn abort() -> void;
}
struct XY { x: [4]c_char, y: [4]c_char }
struct ZF { z: [8]c_char }
union U { xy: XY, zf: ZF }
var gu: U = U { xy: XY { x: ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char], y: ['5' as c_char, '6' as c_char, '7' as c_char, 0] } };
fn main() -> i32 {
    var n: i32 = 0;
    unsafe {
        while (gu.zf.z[n] != (0 as c_char)) {
            n += 1;
        }
    }
    if (n != 7) {
        abort();
    }
    return 0;
}
