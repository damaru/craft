// source: refs/tinycc/tests/tests2/02_printf.c
// tags: portable c89 needs-libc
// run: Hello world
// run: Count = -5
// run: Count = -4
// run: Count = -3
// run: Count = -2
// run: Count = -1
// run: Count = 0
// run: Count = 1
// run: Count = 2
// run: Count = 3
// run: Count = 4
// run: Count = 5
// run: String 'hello', 'there' is 'hello', 'there'
// run: Character 'A' is 'A'
// run: Character 'a' is 'a'
use io = cinclude("stdio.h");
fn main() -> i32 {
    io.printf("Hello world\n");
    var Count: i32 = 0;
    for (Count = -5; Count <= 5; Count += 1) {
        io.printf("Count = %d\n", Count);
    }
    io.printf("String 'hello', 'there' is '%s', '%s'\n", "hello", "there");
    io.printf("Character 'A' is '%c'\n", 65);
    io.printf("Character 'a' is '%c'\n", 'a' as i32);
    return 0;
}
