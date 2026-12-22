// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr53688.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped.
// c-note: __builtin_memcpy/__builtin_memset are written as element
// c-note: loops (memset through the pointer x with explicit pointer
// c-note: arithmetic inside unsafe). globals headline/p are renamed
// c-note: gheadline/gp and accessed inside unsafe.
struct Hdr { part1: [9]c_char, part2: [8]c_char }
var gheadline: [256]c_char = [0 as c_char, ..];
var gp: Hdr = Hdr { part1: [0 as c_char, ..], part2: [0 as c_char, ..] };
extern "C" {
    fn abort() -> void;
}
fn init_fn() -> void {
    var lit1: [9]c_char = ['F' as c_char, 'O' as c_char, 'O' as c_char, 'B' as c_char, 'A' as c_char, 'R' as c_char, 'F' as c_char, 'O' as c_char, 'O' as c_char];
    var lit2: [8]c_char = ['S' as c_char, 'P' as c_char, 'E' as c_char, 'C' as c_char, ' ' as c_char, 'C' as c_char, 'P' as c_char, 'U' as c_char];
    unsafe {
        for (var i: i32 = 0; i < 9; i += 1) {
            gp.part1[i as usize] = lit1[i as usize];
        }
        for (var i2: i32 = 0; i2 < 8; i2 += 1) {
            gp.part2[i2 as usize] = lit2[i2 as usize];
        }
    }
}
fn main() -> i32 {
    var c: i32 = 0;
    var x: ptr c_char = null;
    init_fn();
    unsafe {
        for (var k: i32 = 0; k < 9; k += 1) {
            gheadline[k as usize] = gp.part1[k as usize];
        }
        c = 9;
        x = (&gheadline[0]) as ptr c_char;
        x = x + (c as usize);
        for (var s: i32 = 0; s < 245; s += 1) {
            *(x + (s as usize)) = ' ' as c_char;
        }
        for (var k2: i32 = 0; k2 < 8; k2 += 1) {
            gheadline[(10 + k2) as usize] = gp.part2[k2 as usize];
        }
        c = 18;
        x = (&gheadline[0]) as ptr c_char;
        x = x + (c as usize);
        for (var s2: i32 = 0; s2 < 238; s2 += 1) {
            *(x + (s2 as usize)) = ' ' as c_char;
        }
        if (gheadline[10] != ('S' as c_char)) {
            abort();
        }
    }
    return 0;
}
