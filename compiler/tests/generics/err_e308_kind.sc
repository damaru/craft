// expect: E308 line 8
// q: Q109
// M4b B22 / ISS-675 #4: an explicit type argument of the wrong kind (a value
// where a type belongs) is E308, not silently accepted.
fn id(T: type, x: T) -> T { return x; }

fn main() -> i32 {
    const y: i32 = id(true, 3);
    return 0;
}
