// q: Q50
// Tuples are structs with `f0`, `f1`, ... members; a tuple local and its
// literal share the one generated tuple type, assignment copies the value,
// and `.0`/`.1` project the members (nested tuples included).
// run: 4 9 4 2 5 5 7
use io = cinclude("stdio.h");

fn main() -> i32 {
    var t: (i32, i32) = (1, 2);
    t.0 = t.0 + 3;
    var copy: (i32, i32) = (0, 0);
    copy = t;
    t.1 = 9;
    var n: ((i32, i32), u8) = ((4, 5), 6);
    n.0.0 = n.0.0 + 1;
    const flag: (i32, bool) = (7, true);
    unsafe {
        io.printf("%d %d %d %d %d %d %d\n", t.0, t.1, copy.0, copy.1, n.0.0, n.0.1, flag.0);
    }
    return 0;
}
