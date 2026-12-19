// trap: integer conversion out of range
fn main() -> i32 {
    var x: i32 = 1114112;
    return (x as char) as i32;
}
