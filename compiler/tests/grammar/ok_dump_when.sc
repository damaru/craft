// dump: ast
// q: SY-M12
fn main() -> i32 {
    const x: i32 = when (true) { 1 } else { 2 };
    when (false) { const y: i32 = 1; }
    return x;
}
