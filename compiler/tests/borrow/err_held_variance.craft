// q: Q205
// expect: E017 line 13
// Q205: a `Held(a, T)` field fixes the view's lifetime `a`. Returning a view
// whose other field borrows a local, under the longer named result lifetime
// `a`, makes the local loan reach the body-outliving lifetime: E017.
struct OwnedView(a: lifetime) {
    held: Held(a, i32),
    r: ref(a, i32),
}

fn leak_held(a: lifetime) -> OwnedView(a) {
    var local: i32 = 1;
    const v: OwnedView(_) = OwnedView {
        held: Held(_, i32) {},
        r: &local
    };
    return v;
}

fn main() -> i32 { return 0; }
