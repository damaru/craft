// must_consume linear type dropped without explicit consumption is an error.
// expect: E002 line 15

pragma(must_consume)
struct Ticket {
    id: i32,
}

fn consume(t: Ticket) -> i32 {
    const Ticket { id } = t;
    return id;
}

fn main() -> i32 {
    const t: Ticket = Ticket { id: 1 };
    0
}
