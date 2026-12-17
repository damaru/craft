// source: refs/tinycc/tests/tests2/122_vla_reuse.c
// tags: portable c89 needs-libc
// run: OK
// c-note: The VLA int x[n % 100 + 1] is concretized to a fixed
// c-note: [101]i32 (the maximum bound), declared inside the loop
// c-note: body each iteration. The goto lab repeat loop becomes a
// c-note: while(true) loop; the dead if(0) label block is dropped
// c-note: and first is a bool.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var n: i32 = 0;
    var first: bool = true;
    var p: [101]ptr i32 = [null, ..];
    while (true) {
        var x: [101]i32 = [0, ..];
        if (!first) {
            unsafe {
                if (((&x[0]) as ptr i32) != p[n % 100 + 1]) {
                    io.printf("ERROR: %p %p\n", (&x[0]) as ptr i32, p[n % 100 + 1]);
                    return 1;
                }
            }
        } else {
            unsafe {
                p[n % 100 + 1] = (&x[0]) as ptr i32;
            }
            first = n < 100;
        }
        x[0] = 1;
        x[n % 100] = 2;
        n += 1;
        if (!(n < 100000)) {
            break;
        }
    }
    io.printf("OK\n");
    return 0;
}
