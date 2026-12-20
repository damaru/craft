// Runtime test for std/vec: allocate, push, get, set, pop, len and iterate
// (via Vec.iter()/VecIter.next) with varied values and checked outputs.
use vec = include(std/vec.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    unsafe { io.printf("len0=%zu\n", v.len()); }
    v.push(10);
    v.push(20);
    v.push(30);
    unsafe { io.printf("len3=%zu\n", v.len()); }
    unsafe { io.printf("get=%d,%d,%d\n", v.get(0), v.get(1), v.get(2)); }
    v.set(1, 99);
    unsafe { io.printf("set=%d\n", v.get(1)); }
    match v.pop() {
        Option.Some(x) => { unsafe { io.printf("pop=%d\n", x); } }
        Option.None => { return 1; }
    }
    match v.pop() {
        Option.Some(x) => { unsafe { io.printf("pop=%d\n", x); } }
        Option.None => { return 2; }
    }
    match v.pop() {
        Option.Some(x) => { unsafe { io.printf("pop=%d\n", x); } }
        Option.None => { return 3; }
    }
    match v.pop() {
        Option.Some(_) => { return 4; }
        Option.None => { unsafe { io.printf("empty=1\n"); } }
    }
    unsafe { io.printf("len0b=%zu\n", v.len()); }

    // Growth through repeated push, then get at both ends.
    var i: i32 = 0;
    while i < 10 {
        v.push(i * 3);
        i = i + 1;
    }
    unsafe {
        io.printf("len10=%zu first=%d last=%d\n", v.len(), v.get(0), v.get(9));
    }

    // Iteration: sum 0+3+6+...+27 = 135, count 10.
    var it = v.iter();
    var sum: i32 = 0;
    var count: i32 = 0;
    var running: bool = true;
    while running {
        match it.next() {
            Option.Some(p) => {
                sum = sum + *p;
                count = count + 1;
            }
            Option.None => { running = false; }
        }
    }
    unsafe { io.printf("iter sum=%d count=%d\n", sum, count); }
    return 0;
}
