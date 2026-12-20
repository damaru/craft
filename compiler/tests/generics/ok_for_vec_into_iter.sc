// mode: run
// q: Q85 Q185
// M4b B23: `for x in v` over a generic `Vec`-shaped type goes through the
// generic `IntoIter(Vec(T), It(T))` and `Iterator(It(T), T)` satisfactions.
struct Vec(T: type) { a: T }
struct It(T: type) { x: T }

fn It(T: type).next(self: mut(It(T))) -> Option(T) { return Option.None; }
fn Vec(T: type).into_iter(self: Vec(T)) -> It(T) { return unreachable(); }

satisfy(T: type) Iterator(It(T), T) { const next = It(T).next; }
satisfy(T: type) IntoIter(Vec(T), It(T)) { const into_iter = Vec(T).into_iter; }

fn walk(T: type, v: Vec(T)) -> i32 {
    var n: i32 = 0;
    for x in v { n = n + 1; }
    return n;
}

fn main() -> i32 {
    return 0;
}
