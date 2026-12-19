// q: Q71
// Requirement dispatch (Requirement 37): a primitive satisfaction is the
// built-in operator (`Ord(i32)` gives `<`), a user satisfaction calls the
// bound function's instance (`Talk(Dog)` -> `dog_speak`), a generic
// satisfaction with a `where` clause resolves under its own instance
// (`Talk(Pair(T)) where Ord(T)`), `Drop(Guard)` resolves to the drop glue,
// and `for v in c` goes through `IntoIter(Cnt, It)` / `Iterator(It, i32)`.
// The emitted instantiations are `static` C definitions in the using unit.
// run: prim=1
// xfail: ISS-749 legacy build path: the argc/argv entry form and generic/iterator lowering are not in the HIR-slice build (M6c2/SIR build switch)
use io = cinclude("stdio.h");

requirement Talk(T: type) {
    fn speak(self: ref(T)) -> i32;
}

struct Dog { age: i32 }
fn dog_speak(self: ref(Dog)) -> i32 { return self.age; }
satisfy Talk(Dog) { const speak = dog_speak; }

struct Pair(T: type) { a: T, b: T }
fn pair_speak(T: type, self: ref(Pair(T))) -> i32 where Ord(T) {
    const a: ref(T) = &self.a;
    const b: ref(T) = &self.b;
    if a < b { return 1; }
    return 0;
}
satisfy(T: type) Talk(Pair(T)) where Ord(T) { const speak = pair_speak; }

var dropped: i32 = 0;
struct Guard { id: i32 }
fn guard_drop(self: mut(Guard)) -> void {
    unsafe { dropped = dropped + 1; }
    self.id = 0;
}
satisfy Drop(Guard) { const drop = guard_drop; }

struct Cnt { n: i32 }
struct It { i: i32, n: i32 }
fn It.next(self: mut(It)) -> Option(i32) {
    if self.i >= self.n { return Option.None; }
    const v: i32 = self.i;
    self.i = self.i + 1;
    return Option.Some(v);
}
satisfy Iterator(It, i32) { const next = It.next; }
fn Cnt.into_iter(self: Cnt) -> It { return It { i: 0, n: self.n }; }
satisfy IntoIter(Cnt, It) { const into_iter = Cnt.into_iter; }

fn sum(c: Cnt) -> i32 {
    var s: i32 = 0;
    for v in c { s = s + v; }
    return s;
}

fn lt(T: type, x: ref(T), y: ref(T)) -> bool where Ord(T) {
    return x < y;
}

fn main() -> i32 {
    var a: i32 = 3;
    var b: i32 = 7;
    const prim: bool = lt(i32, &a, &b);
    var d: Dog = Dog { age: 5 };
    if d.speak() != 5 { return 1; }
    var p: Pair(i32) = Pair { a: 1, b: 2 };
    if p.speak() != 1 { return 2; }
    var q: Pair(i32) = Pair { a: 4, b: 2 };
    if q.speak() != 0 { return 3; }
    {
        var g: Guard = Guard { id: 9 };
        g.id = g.id + 1;
    }
    unsafe { if dropped != 1 { return 4; } }
    if sum(Cnt { n: 4 }) != 6 { return 5; }
    unsafe {
        io.printf("prim=%d\n", prim as i32);
    }
    return 0;
}
