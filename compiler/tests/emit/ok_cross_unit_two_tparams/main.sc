// q: Q109
// Cross-unit generic with two type parameters: both arguments must be
// substituted independently in the signature and instantiation name.
// run: 42 7
use m = include("mod.sc");
use io = cinclude("stdio.h");

fn main() -> i32 {
    const y: u64 = m.pick_second(7 as i32, 42 as u64, true);
    const x: i32 = m.first_of(7 as i32, 42 as u64);
    unsafe { io.printf("%llu %d\n", y, x); }
    return 0;
}
