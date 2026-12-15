// expect: E505 line 1
// skip: M4b defect: a generic satisfaction's own type parameter is unresolved (E200) in its argument list
// q: Q156
// A candidate satisfaction whose `where` fails gives E505 naming the failing
// clause: `Has(Vec(P))` matches `satisfy(T) Has(Vec(T)) where Ord(T)` but P
// has no `Ord`.
requirement Has(T: type) { }

struct Vec(T: type) { item: T }

satisfy(T: type) Has(Vec(T)) where Ord(T) { }

struct P { x: i32 }

fn need(T: type, x: T) -> T where Has(T) {
    return x;
}

fn apply(v: Vec(P)) -> Vec(P) {
    return need(Vec(P), v);
}

fn main() -> i32 {
    return 0;
}
