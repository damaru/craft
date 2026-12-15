fn flip(b: bool) -> bool {
    match b {
        true => { return false; }
        false => { return true; }
    }
}

theorem flip_twice(b: bool) -> eq(bool, flip(flip(b)), b) {
    match b {
        true => { return refl(); }
        false => { return refl(); }
    }
}

fn main() -> i32 {
    if flip(flip(true)) { return 0; }
    return 1;
}