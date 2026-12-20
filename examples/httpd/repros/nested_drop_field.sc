// Repro: a struct with a custom Drop does not drop its fields after its own
// drop runs (spec §9.8/Q75 says own drop then fields in reverse order).
// Expected output: outer drop, then inner drop 2, inner drop 1.
// Actual output: outer drop only.
use io = cinclude("stdio.h");
struct Inner { n: i32 }
fn inner_drop(self: ^Inner) -> void { unsafe { io.printf("inner drop %d\n", self.n); } }
satisfy Drop(Inner) { const drop = inner_drop; }
struct Outer { a: Inner, b: Inner }
fn outer_drop(self: ^Outer) -> void { unsafe { io.printf("outer drop %d %d\n", self.a.n, self.b.n); } }
satisfy Drop(Outer) { const drop = outer_drop; }
fn main() -> i32 {
    var o: Outer = Outer { a: Inner { n: 1 }, b: Inner { n: 2 } };
    drop(o);
    return 0;
}
