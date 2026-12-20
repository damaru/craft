// q: Q109
// Same-unit generics baseline: a generic struct/method with `where Copy(T)`,
// a generic free function returning `Option(T)`, and a generic `for x in c`
// through `IntoIter`/`Iterator` satisfactions all defined in this unit.  This
// guards the same-unit path while cross-unit instantiation is exercised by
// ok_cross_unit_generic.
// run: bag=5/7
// run: wrap=3
// run: sum=30
use io = cinclude("stdio.h");

struct PairVec(T: type) { a: T, b: T }
struct PairIt(T: type) { v: PairVec(T), pos: i32 }

fn PairIt(T: type).next(self: mut(PairIt(T))) -> Option(T) where Copy(T) {
    if self.pos == 0 {
        self.pos = 1;
        return Some(self.v.a);
    }
    if self.pos == 1 {
        self.pos = 2;
        return Some(self.v.b);
    }
    return None;
}

fn PairVec(T: type).into_iter(self: PairVec(T)) -> PairIt(T) {
    return PairIt(T) { v: self, pos: 0 };
}

satisfy(T: type) Iterator(PairIt(T), T) where Copy(T) { const next = PairIt.next; }
satisfy(T: type) IntoIter(PairVec(T), PairIt(T)) { const into_iter = PairVec.into_iter; }

struct Bag(T: type) { n: i32, v: T }

fn Bag(T: type).new(v: T) -> Bag(T) { return Bag(T) { n: 0, v: v }; }
fn Bag(T: type).bump(self: mut(Bag(T)), by: i32) -> void { self.n = self.n + by; }
fn Bag(T: type).value(self: ref(Bag(T))) -> T where Copy(T) { return self.v; }
fn wrap(T: type, v: T) -> Option(T) where Copy(T) { return Some(v); }

fn main() -> i32 {
    var b: Bag(i32) = Bag(i32).new(7);
    b.bump(5);
    unsafe { io.printf("bag=%d/%d\n", b.n, b.value()); }
    match wrap(3) {
        Option.Some(x) => { unsafe { io.printf("wrap=%d\n", x); } }
        Option.None => { unsafe { io.printf("wrap=none\n"); } }
    }
    var sum: i32 = 0;
    for x in (PairVec(i32) { a: 10, b: 20 }) {
        sum = sum + x;
    }
    unsafe { io.printf("sum=%d\n", sum); }
    return 0;
}
