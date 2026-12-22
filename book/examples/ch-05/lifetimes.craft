fn longer(a: lifetime, x: str(a), y: str(a)) -> str(a) {
    if x.len >= y.len {
        return x;
    }
    return y;
}

fn main() -> i32 {
    const s = longer("short", "longer string");
    return s.len as i32;
}