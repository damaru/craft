// mode: run
// q: Q76
// M4b B22 / ISS-675 #4: a function declares a lifetime parameter `a` and
// ties a borrow parameter and its result to it; the call elides it.
fn id(a: lifetime, x: ref(a, i32)) -> ref(a, i32) { return x; }

fn main() -> i32 {
    var n: i32 = 1;
    const r: ref(_, i32) = id(&n);
    return 0;
}
