// source: refs/tinycc/tests/tests2/21_char_array.c
// tags: portable c89 needs-libc
// run: hello
// run: h: 104
// run: e: 101
// run: l: 108
// run: l: 108
// run: o: 111
// run: copied string is hello
// c-note: the string literal becomes a [6]c_char array; the
// c-note: *p++ loops are sequenced inside unsafe.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var x: i32 = 'a' as i32;
    var y: c_char = x as c_char;
    if (y == (0 as c_char)) {
    }
    var a_arr: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0 as c_char];
    var a: ptr c_char = (&a_arr[0]) as ptr c_char;
    io.printf("%s\n", a);
    var b: ptr c_char = null;
    unsafe {
        b = a;
        while (true) {
            var ch: c_char = *b;
            if (ch == (0 as c_char)) {
                break;
            }
            io.printf("%c: %d\n", ch as i32, ch as i32);
            b = b + 1;
        }
    }
    var destarray: [10]c_char = [0 as c_char, ..];
    var dest: ptr c_char = (&destarray[0]) as ptr c_char;
    var src: ptr c_char = a;
    unsafe {
        while (true) {
            var sch: c_char = *src;
            if (sch == (0 as c_char)) {
                break;
            }
            *dest = sch;
            dest = dest + 1;
            src = src + 1;
        }
        *dest = 0 as c_char;
    }
    io.printf("copied string is %s\n", (&destarray[0]) as ptr c_char);
    return 0;
}
