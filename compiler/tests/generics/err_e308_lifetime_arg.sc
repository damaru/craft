// expect: E308 line 8
// q: Q76
// M4b B22 / ISS-675 #4: a lifetime parameter is never passed at a call
// (borrow-checker.md §10.6): naming one as an argument is E308.
fn id(a: lifetime, x: ref(a, i32)) -> ref(a, i32) { return x; }

fn pass(a: lifetime, y: ref(a, i32)) -> ref(a, i32) {
    return id(a, y);
}

fn main() -> i32 { return 0; }
