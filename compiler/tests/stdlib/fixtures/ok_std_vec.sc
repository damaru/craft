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
    // Index operator (literal and usize variable keys) through Vec's
    // satisfy Index(Vec(T), usize, T) implementation.
    const x0: i32 = v[0];
    const x2: i32 = v[2];
    var ik: usize = 1;
    const xk: i32 = v[ik];
    unsafe { io.printf("idx=%d,%d,%d\n", x0, xk, x2); }
    v[1] = 25;
    const r1: &i32 = &v[1];
    unsafe { io.printf("setidx=%d ref=%d\n", v[1], *r1); }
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

    // Consuming iteration: Vec.into_iter transfers the buffer to VecIntoIter,
    // so the Vec's own drop must not free it; breaking drops the iterator.
    var cv: vec.Vec(i32) = vec.Vec(i32).new();
    var k: i32 = 0;
    while k < 5 {
        cv.push(k);
        k = k + 1;
    }
    var csum: i32 = 0;
    for x in cv {
        csum = csum + x;
    }
    unsafe { io.printf("consume sum=%d\n", csum); }

    var bv: vec.Vec(i32) = vec.Vec(i32).new();
    bv.push(3);
    bv.push(4);
    bv.push(5);
    var bsum: i32 = 0;
    for x in bv {
        bsum = bsum + x;
        if x == 4 { break; }
    }
    unsafe { io.printf("consume break=%d\n", bsum); }
    return 0;
}
