// mode: run
// exit: 6
// q: Q136
// ISS-682: Plain(T) is a compiler-provided structural requirement for the
// inert value types: primitives, and arrays, tuples, structs and enums of
// Plain types are all answered; a `where Plain(T)` bound accepts them and
// rejects a borrow, a `gc` handle or a `Drop` type (see err_e505_plain_str
// and err_e505_plain_drop).
struct Pair { a: i32, b: f64 }
enum Colour { Red, Green }

fn keep(T: type, x: T) -> T where Plain(T) {
    return x;
}

fn main() -> i32 {
    const i: i32 = keep(i32, 3);
    const f: f64 = keep(f64, 1.5);
    const p: Pair = keep(Pair, Pair { a: 1, b: 2.0 });
    const c: Colour = keep(Colour, Colour.Red);
    const arr: [4]u8 = keep([4]u8, [1, 2, 3, 4]);
    return i + p.a + arr[0] as i32 + (c as i32) + f as i32;
}
