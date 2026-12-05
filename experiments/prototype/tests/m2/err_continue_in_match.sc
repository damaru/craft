// expect: line 5
fn main() -> void {
    const x: i32 = 1;
    match x {
        1 => { continue; }
        default => { }
    }
}
