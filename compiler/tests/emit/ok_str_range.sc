// Range slicing on a str base yields a str view whose length and bytes are
// computed from the bounds (the prelude str has no element field).
// run: 2 bc 4
use io = cinclude("stdio.h");

fn main() -> i32 {
    const s: str = "abcd";
    const mid: str = s[1..3];
    io.printf("%d %c%c %d\n", mid.len as i32, mid[0], mid[1], s.len as i32);
    return 0;
}
