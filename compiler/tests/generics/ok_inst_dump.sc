// dump: insts
// Dump coverage for the instantiation table: two calls of one generic
// function with the same explicit type argument deduplicate to one record.
fn id(T: type, x: T) -> T {
    return x;
}

fn main() -> i32 {
    const a: i32 = id(i32, 1);
    const b: i32 = id(i32, 2);
    return a + b;
}
