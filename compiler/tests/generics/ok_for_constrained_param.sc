// q: Q85
// M4b B23 / ISS-675 #2: a `for` over a `TY_PARAM` constrained by
// `Iterator(I, T)` iterates it, taking the item type from the constraint.
struct It { i: i32, n: i32 }

fn It.next(self: mut(It)) -> Option(i32) {
    if self.i >= self.n { return Option.None; }
    const v: i32 = self.i;
    self.i = self.i + 1;
    return Option.Some(v);
}

satisfy Iterator(It, i32) { const next = It.next; }

fn sum(I: type, it: I) -> i32 where Iterator(I, i32) {
    var s: i32 = 0;
    for x in it { s = s + x; }
    return s;
}

fn first(I: type, T: type, it: I, fallback: T) -> T where Iterator(I, T) {
    for x in it { return x; }
    return fallback;
}

fn main() -> i32 {
    var it = It { i: 0, n: 3 };
    return sum(It, it);
}
