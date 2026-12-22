// mode: run
// exit: 6
// q: Q94 Q140
// M4b ISS-674: the prelude satisfies Add..Rem for every primitive numeric
// type, so `where Add(T)` is satisfiable at a concrete integer type and the
// body's `x + x` has the result type the requirement operation declares.
fn twice(T: type, x: T) -> T where Add(T) {
    return x + x;
}

fn main() -> i32 {
    const r: i32 = twice(i32, 3);
    return r;
}
