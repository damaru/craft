// expect: E013 line 9 col 8
// expect: E013 line 12 col 13
// q: Q55
// Spec §11.4: gc(T) may not contain an owner; the collector runs no finalisers.
struct Holder {
    p: own(i32),
}

fn bad(g: gc(own(i32))) -> void {
}

fn also_bad(h: gc(Holder)) -> void {
}

fn main() -> i32 {
    return 0;
}
