// q: Q85
// M4b ISS-674: the result of `Iterator.next()` in a generic body is the
// signature's `Option(T)`, so it coerces to the declared return type.
struct Counter { n: i32 }

fn counter_next(self: mut(Counter)) -> Option(i32) {
    return Some(self.n);
}
satisfy Iterator(Counter, i32) { const next = counter_next; }

fn nextv(I: type, T: type, var it: I) -> Option(T) where Iterator(I, T) {
    return it.next();
}

fn main() -> i32 {
    var c = Counter { n: 1 };
    const r: Option(i32) = nextv(Counter, i32, c);
    return 0;
}
