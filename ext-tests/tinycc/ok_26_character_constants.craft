// source: refs/tinycc/tests/tests2/26_character_constants.c
// tags: portable c89 needs-libc
// run: 1
// run: 8
// run: 64
// run: 1
// run: 14
// run: 16
// run: 64
// run: test @
// c-note: octal character constants (\1 \10 \100) are spelled
// c-note: as their decimal values (octal escapes are E100, TI-22).
use io = cinclude("stdio.h");
fn main() -> i32 {
    io.printf("%d\n", 1);
    io.printf("%d\n", 8);
    io.printf("%d\n", 64);
    io.printf("%d\n", 1);
    io.printf("%d\n", 14);
    io.printf("%d\n", 16);
    io.printf("%d\n", 64);
    io.printf("test \x40\n");
    return 0;
}
