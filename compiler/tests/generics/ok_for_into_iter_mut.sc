// mode: run
// q: Q185
// M4b B23: `for x in ^v` through `IntoIter(mut(Vec(T)), It(T))` with a local
// `Vec`-shaped generic type: the iterator is built from the exclusive borrow.
struct Vec(T: type) { a: T }
struct It(T: type) { x: T }

fn It(T: type).next(self: mut(It(T))) -> Option(T) { return Option.None; }
fn Vec(T: type).into_iter(self: mut(Vec(T))) -> It(T) { return unreachable(); }

satisfy(T: type) Iterator(It(T), T) { const next = It(T).next; }
satisfy(T: type) IntoIter(mut(Vec(T)), It(T)) { const into_iter = Vec(T).into_iter; }

fn walk(T: type, v: Vec(T)) -> i32 {
    var n: i32 = 0;
    var m: Vec(T) = v;
    for x in ^m { n = n + 1; }
    return n;
}

fn main() -> i32 {
    return 0;
}
