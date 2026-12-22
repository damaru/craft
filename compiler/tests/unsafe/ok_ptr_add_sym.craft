// mode: run
// q: Q66
// ISS-720: pointer addition is symmetric inside unsafe (both p + n and n + p).
fn advance(p: ptr const c_char) -> ptr const c_char {
    unsafe {
        var q: ptr const c_char = p + (2 as usize);
        return (10 as usize) + q;
    }
}

fn main() -> i32 {
    return 0;
}
