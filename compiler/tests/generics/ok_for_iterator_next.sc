// q: Q85
// M4b B23: a generic body uses `where Iterator(I, i32)` by calling the
// requirement's `next` operation on its parameter (spec/generics.md §4).
struct It { i: i32, n: i32 }

fn It.next(self: mut(It)) -> Option(i32) {
    if self.i >= self.n { return Option.None; }
    const v: i32 = self.i;
    self.i = self.i + 1;
    return Option.Some(v);
}

satisfy Iterator(It, i32) { const next = It.next; }

fn first(I: type, it: I) -> i32 where Iterator(I, i32) {
    var x: I = it;
    const v: Option(i32) = x.next();
    return 0;
}

fn main() -> i32 {
    var it = It { i: 0, n: 2 };
    const r: i32 = first(It, it);
    return r;
}
