// Runtime test for Vec element drops: Drop(Vec(T)) and Drop(VecIntoIter(T))
// drop live elements in reverse index order, as do clear and truncate.
use vec = include(std/vec.sc);
use io = cinclude("stdio.h");
use std_io = include(std/io.sc);

struct D {
    n: i32,
}

fn D.drop(self: ^D) -> void {
    unsafe { io.printf("d%d\n", self.n); }
}

satisfy Drop(D) {
    const drop = D.drop;
}

fn main() -> i32 {
    var v: vec.Vec(D) = vec.Vec.new();
    v.push(D { n: 1 });
    v.push(D { n: 2 });
    v.push(D { n: 3 });
    drop(v);

    var c: vec.Vec(D) = vec.Vec.new();
    c.push(D { n: 10 });
    c.push(D { n: 20 });
    c.clear();

    var t: vec.Vec(D) = vec.Vec.new();
    t.push(D { n: 100 });
    t.push(D { n: 200 });
    t.push(D { n: 300 });
    t.truncate(1);
    drop(t);

    var w: vec.Vec(D) = vec.Vec.new();
    w.push(D { n: 4 });
    w.push(D { n: 5 });
    var it: vec.VecIntoIter(D) = w.into_iter();
    drop(it);

    return 0;
}
