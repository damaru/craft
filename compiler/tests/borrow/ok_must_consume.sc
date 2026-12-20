// mode: run
// must_consume linear type explicitly consumed before scope exit succeeds.

pragma(must_consume)
struct Ticket {
    id: i32,
}

fn consume(t: Ticket) -> i32 {
    const Ticket { id } = t;
    return id;
}

fn main() -> i32 {
    const t: Ticket = Ticket { id: 7 };
    const id: i32 = consume(t);
    if id != 7 { return 1; }
    0
}
