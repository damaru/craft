// dump: drops
// q: Q43 Q41
// Q43: an overwriting assignment evaluates the new value, drops the old
// value, then stores the new one; the old owner is dropped exactly once.
struct Holder {
    p: own(i32),
    n: i32,
}

fn f() -> i32 {
    var p: own(i32) = box(1);
    p = box(2);
    var h: Holder = Holder { p: box(3), n: 4 };
    h.p = box(5);
    return *p + *h.p + h.n;
}

fn main() -> i32 {
    return f();
}
