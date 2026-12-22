// q: Q70
// M6c2: memory intrinsics (swap, replace, take) lowered through SIR.
// run: a=99 b=10 prev=20 taken=7
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: i32 = 10;
    var b: i32 = 20;
    swap(^a, ^b);
    const prev: i32 = replace(^a, 99);
    var opt: Option(i32) = Option.Some(7);
    const taken: Option(i32) = take(^opt);
    var tv: i32 = 0;
    match taken {
        Option.Some(v) => { tv = v; }
        Option.None => { tv = -1; }
    }
    match opt {
        Option.Some(_) => { return 6; }
        Option.None => {}
    }
    unsafe {
        io.printf("a=%d b=%d prev=%d taken=%d\n", a, b, prev, tv);
    }
    if a != 99 { return 1; }
    if b != 10 { return 2; }
    if prev != 20 { return 3; }
    if tv != 7 { return 4; }
    return 0;
}
