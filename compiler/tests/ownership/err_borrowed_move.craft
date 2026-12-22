// q: Q37
// Q37: moving out of a place reached through a borrow is E002.
// expect: E002 line 10
struct Pair {
    p: own(i32),
    n: i32,
}

fn take_ref(r: ref(Pair)) -> own(i32) {
    const q: own(i32) = r.p;
    return q;
}

fn main() -> i32 {
    const s: Pair = Pair { p: box(1), n: 2 };
    const q: own(i32) = take_ref(&s);
    return *q + s.n;
}
