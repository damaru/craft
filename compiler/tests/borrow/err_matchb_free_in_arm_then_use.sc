// q: Q41 Q82 Q124
// Port of prototype matchb/err_free_in_arm_then_use.sc: freeing an owner in
// one arm makes the match join Moved (an inserted drop runs on the default
// arm), so using the owner after the match is E002 (Q82).
// expect: E002 line 12 col 18
fn f(n: i32) -> i32 {
    const c: own(i32) = box(1);
    match n {
        1 => { free(c); }
        default => { }
    }
    var x: i32 = *c;
    return x;
}

fn main() -> i32 {
    return f(1);
}
