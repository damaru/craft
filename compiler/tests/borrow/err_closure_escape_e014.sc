// q: Q84
// expect: E014 line 8
// §10.6: a stack closure that captures a local borrow cannot outlive that
// borrow. Returning `f` (which captures `&y`) as the result tied to lifetime
// `a` makes the capture loan reach `a`'s end marker: E014.
fn leak(a: lifetime) -> ref(a, (i32) -> i32) {
    var y: i32 = 1;
    const f: ref((i32) -> i32) = (b: i32) use [&y] -> i32 => b + y;
    return f;
}
fn main() -> i32 { return 0; }
