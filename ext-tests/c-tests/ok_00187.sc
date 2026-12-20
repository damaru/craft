// source: refs/c-testsuite/tests/single-exec/00187.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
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
// c-note: InChar is a c_int so the == EOF comparison type-checks (C's
// EOF is an int); EOF is a C macro and has no SafeC spelling, so it is declared as
// a const; the assignment-inside-condition loops become while(true) with
// the test after the assignment; ShowChar is a c_char; the fgetc and getc
// loops each read all 12 bytes of the file; sizeof(freddy) is
// sizeof([7]c_char)
extern "C" {
    type FILE;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fopen(path: ptr const c_char, mode: ptr const c_char) -> ptr FILE;
    fn fwrite(s: ptr const c_char, size: usize, n: usize, f: ptr FILE) -> usize;
    fn fread(p: ptr void, size: usize, n: usize, f: ptr FILE) -> usize;
    fn fclose(f: ptr FILE) -> c_int;
    fn fgetc(f: ptr FILE) -> c_int;
    fn getc(f: ptr FILE) -> c_int;
    fn fgets(s: ptr c_char, n: c_int, f: ptr FILE) -> ptr c_char;
}
const EOF: c_int = -1;
fn main() -> i32 { unsafe {
    var f: ptr FILE = fopen("fred.txt", "w");
    var r1: usize = fwrite("hello\nhello\n", 1, 12, f);
    var r2: c_int = fclose(f);
    var freddy: [7]c_char = [0, ..];
    f = fopen("fred.txt", "r");
    var r3: usize = fread(raw_ptr(freddy) as ptr void, 1, 6, f);
    if (r3 != 6) {
        var r4: c_int = printf("couldn't read fred.txt\n");
    }
    freddy[6] = '\0' as c_char;
    var r5: c_int = fclose(f);
    var r6: c_int = printf("%s", raw_ptr(freddy) as ptr const c_char);
    var inchar: c_int = 0;
    var showchar: c_char = 0;
    f = fopen("fred.txt", "r");
    while (true) {
        inchar = fgetc(f);
        if (inchar == EOF) { break; }
        showchar = inchar as c_char;
        if (showchar < ' ' as c_char) {
            showchar = '.' as c_char;
        }
        var r7: c_int = printf("ch: %d '%c'\n", inchar, showchar);
    }
    var r8: c_int = fclose(f);
    f = fopen("fred.txt", "r");
    while (true) {
        inchar = getc(f);
        if (inchar == EOF) { break; }
        showchar = inchar as c_char;
        if (showchar < ' ' as c_char) {
            showchar = '.' as c_char;
        }
        var r9: c_int = printf("ch: %d '%c'\n", inchar, showchar);
    }
    var r10: c_int = fclose(f);
    f = fopen("fred.txt", "r");
    var p: ptr c_char = null;
    while (true) {
        p = fgets(raw_ptr(freddy) as ptr c_char, sizeof([7]c_char) as c_int, f);
        if (p == null) { break; }
        var r11: c_int = printf("x: %s", raw_ptr(freddy) as ptr const c_char);
    }
    var r12: c_int = fclose(f);
    return 0;
} }
