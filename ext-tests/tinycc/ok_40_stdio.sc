// source: refs/tinycc/tests/tests2/40_stdio.c
// tags: portable c89 needs-libc
// run: hello
// run: ch: 104 'h'
// run: ch: 101 'e'
// run: ch: 108 'l'
// run: ch: 108 'l'
// run: ch: 111 'o'
// run: ch: 10 '.'
// run: ch: 104 'h'
// run: ch: 101 'e'
// run: ch: 108 'l'
// run: ch: 108 'l'
// run: ch: 111 'o'
// run: ch: 10 '.'
// run: ch: 104 'h'
// run: ch: 101 'e'
// run: ch: 108 'l'
// run: ch: 108 'l'
// run: ch: 111 'o'
// run: ch: 10 '.'
// run: ch: 104 'h'
// run: ch: 101 'e'
// run: ch: 108 'l'
// run: ch: 108 'l'
// run: ch: 111 'o'
// run: ch: 10 '.'
// run: x: hello
// run: x: hello
// c-note: fread/fwrite/fgets/getc are absent from c99.sc:
// c-note: extern decls using the io.FILE type.
// c-note: EOF is folded to -1 (limits/stdio macros are not exposed, TI-31).
// c-note: fred.txt contents are held in a local c_char array for fwrite.

use io = cinclude("stdio.h");
extern "C" {
    fn fopen(path: ptr const c_char, mode: ptr const c_char) -> ptr io.FILE;
    fn fclose(f: ptr io.FILE) -> c_int;
    fn fread(p: ptr void, size: usize, n: usize, f: ptr io.FILE) -> usize;
    fn fwrite(p: ptr const void, size: usize, n: usize, f: ptr io.FILE) -> usize;
    fn fgetc(f: ptr io.FILE) -> c_int;
    fn getc(f: ptr io.FILE) -> c_int;
    fn fgets(s: ptr c_char, n: c_int, f: ptr io.FILE) -> ptr c_char;
}
fn main() -> i32 {
    var msg: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, '\n' as c_char, 'h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, '\n' as c_char];
    var freddy: [7]c_char = [0 as c_char, ..];
    var f: ptr io.FILE = fopen("fred.txt", "w");
    var wr: usize = fwrite((&msg[0]) as ptr const void, 1 as usize, 12 as usize, f);
    var cl: c_int = fclose(f);
    f = fopen("fred.txt", "r");
    var nr: usize = fread((&freddy[0]) as ptr void, 1 as usize, 6 as usize, f);
    if (nr != (6 as usize)) {
        io.printf("couldn't read fred.txt\n");
    }
    freddy[6] = 0 as c_char;
    cl = fclose(f);
    io.printf("%s", (&freddy[0]) as ptr const c_char);
    var inch: i32 = 0;
    var showc: c_char = 0 as c_char;
    f = fopen("fred.txt", "r");
    while (true) {
        inch = fgetc(f) as i32;
        if (inch == -1) { break; }
        showc = inch as c_char;
        if (showc < (' ' as c_char)) {
            showc = '.' as c_char;
        }
        io.printf("ch: %d '%c'\n", inch, showc as i32);
    }
    cl = fclose(f);
    f = fopen("fred.txt", "r");
    while (true) {
        inch = getc(f) as i32;
        if (inch == -1) { break; }
        showc = inch as c_char;
        if (showc < (' ' as c_char)) {
            showc = '.' as c_char;
        }
        io.printf("ch: %d '%c'\n", inch, showc as i32);
    }
    cl = fclose(f);
    f = fopen("fred.txt", "r");
    var gr: ptr c_char = fgets((&freddy[0]) as ptr c_char, 7 as c_int, f);
    while (gr != null) {
        io.printf("x: %s", (&freddy[0]) as ptr const c_char);
        gr = fgets((&freddy[0]) as ptr c_char, 7 as c_int, f);
    }
    cl = fclose(f);
    return 0;
}
