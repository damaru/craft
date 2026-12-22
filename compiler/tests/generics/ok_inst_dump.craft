// dump: insts
// D14: the instantiation table of a small program.  Two calls of one generic
// function with the same explicit type argument deduplicate to one record;
// two calls that differ only in a `const n` argument are two instantiations
// (Requirement 18, Q109).
fn id(T: type, x: T) -> T {
    return x;
}

fn width(const n: usize) -> usize {
    return n;
}

fn main() -> i32 {
    const a: i32 = id(i32, 1);
    const b: i32 = id(i32, 2);
    const w: usize = width(2) + width(3);
    return a + b + (w as i32);
}
