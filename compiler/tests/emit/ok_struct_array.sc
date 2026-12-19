// q: Q68
// Arrays, nested arrays, struct fields and assignment copies.
// run: 1 9 6 6 5 6
use io = cinclude("stdio.h");

struct Pair { a: i32, b: i32 }
struct Holder { xs: [3]i32, n: i32 }

fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    var b: [4]i32 = [0, 0, 0, 0];
    b = a;
    b[1] = 9;
    var m: [2][3]i32 = [[1, 2, 3], [4, 5, 6]];
    var n: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
    n = m;
    var h: Holder = Holder { xs: [7, 8, 9], n: 3 };
    var h2: Holder = h;
    h2.xs[1] = 11;
    var p: Pair = Pair { a: 5, b: 6 };
    var q: Pair = p;
    io.printf("%d %d %d %d %d %d\n", a[1], b[1], m[1][2], n[1][2], p.a, q.b);
    return 0;
}
