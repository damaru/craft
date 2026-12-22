// q: Q185
// A user iterator: `for v in c` goes through Iterator(It, i32) with
// IntoIter(Cnt, It), calling next(^it) and stopping on None.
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
