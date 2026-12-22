// q: Q68
// [0]T and a field-less struct occupy one byte and have size 1.
// run: 1 1 2 7
use io = cinclude("stdio.h");

struct Empty {}
struct HasZero { z: [0]i32, x: u8 }

fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    var z: [0]i32;
    var e: Empty;
    var h: HasZero = HasZero { z: z, x: 7 };
    io.printf("%d %d %d %d\n", sizeof([0]i32) as i32, sizeof(Empty) as i32,
              sizeof(HasZero) as i32, h.x as i32);
    return a[0] - 1;
}
