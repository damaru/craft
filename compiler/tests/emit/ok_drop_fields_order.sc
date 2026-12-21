// run: outer drop 1 2
// run: inner drop 2
// run: inner drop 1
// q: Q75
// Dropping a value with a custom Drop runs its own drop first and then drops
// its fields in reverse declaration order (Q75, spec §9.8/§10.3).
use io = cinclude("stdio.h");
struct Inner { n: i32 }
fn inner_drop(self: ^Inner) -> void {
    unsafe { io.printf("inner drop %d\n", self.n); }
}
satisfy Drop(Inner) { const drop = inner_drop; }
struct Outer { a: Inner, b: Inner }
fn outer_drop(self: ^Outer) -> void {
    unsafe { io.printf("outer drop %d %d\n", self.a.n, self.b.n); }
}
satisfy Drop(Outer) { const drop = outer_drop; }
fn main() -> i32 {
    var o: Outer = Outer { a: Inner { n: 1 }, b: Inner { n: 2 } };
    drop(o);
    return 0;
}
