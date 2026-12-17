// q: Q36
// Q36: moving an owned field out of a struct without destructuring is E002.
// expect: E002 line 11
struct Pair {
    p: own(i32),
    n: i32,
}

fn main() -> i32 {
    const s: Pair = Pair { p: box(1), n: 2 };
    const q: own(i32) = s.p;
    return *q + s.n;
}
