// source: refs/tinycc/tests/tests2/29_array_address.c
// tags: portable c89 needs-libc
// run: bcdef
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn main() -> i32 {
    var a: [10]c_char = [0 as c_char, ..];
    unsafe {
        cs.strcpy((&a[0]) as ptr c_char, "abcdef");
        io.printf("%s\n", (&a[1]) as ptr c_char);
    }
    return 0;
}
