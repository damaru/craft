fn flip(b: bool) -> bool {
    match b {
        true => { return false; }
        false => { return true; }
    }
}

law flip_twice(b: bool) -> eq(bool, flip(flip(b)), b) by proof;

comptime fn flip_twice(b: bool) -> eq(bool, flip(flip(b)), b) {
    match b {
        true => { return refl(); }
        false => { return refl(); }
    }
}

fn main() -> i32 {
    if flip(flip(true)) { return 0; }
    return 1;
}