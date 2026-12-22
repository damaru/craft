// q: Q54 Q75 Q135
// run: value=7
// run: drop=3
// run: consume=3
// run: drop=7
// A dyn_own trait object runs the payload's user Drop and frees the boxed
// allocation when dropped; a consuming `self: own(T)` operation moves the
// payload into the bound function, whose own(T) parameter releases it once.
use io = cinclude("stdio.h");

struct Owned { n: i32 }
fn owned_drop(self: mut(Owned)) -> void {
    unsafe { io.printf("drop=%d\n", self.n); }
}
satisfy Drop(Owned) { const drop = owned_drop; }

requirement Reader(T: type) {
    fn value(self: ref(T)) -> i32;
    fn consume(self: own(T)) -> i32;
}
fn owned_value(self: ref(Owned)) -> i32 { return self.n; }
fn owned_consume(self: own(Owned)) -> i32 { return self.n; }
satisfy Reader(Owned) {
    const value = owned_value;
    const consume = owned_consume;
}

fn main() -> i32 {
    var o: dyn_own(Reader) = box(Owned { n: 7 });
    const v: i32 = o.value();
    unsafe { io.printf("value=%d\n", v); }
    var c: dyn_own(Reader) = box(Owned { n: 3 });
    const z: i32 = c.consume();
    unsafe { io.printf("consume=%d\n", z); }
    if v != 7 || z != 3 { return 1; }
    return 0;
}
