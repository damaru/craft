// expect: E505 line 6
// q: Q136
// ISS-682: a generic union's type parameter must be constrained by
// `Plain(T)`, not `Copy(T)`: Copy allows borrows and `gc` handles, which an
// untagged union may not hold, so the declaration itself is E505.
union Raw(T: type) where Copy(T) {
    val: T,
    bytes: [8]u8,
}

fn main() -> i32 {
    return 0;
}
