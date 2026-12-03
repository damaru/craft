// expect: contains itself by value
// a struct cannot hold itself by value; the checker reports it (no incomplete-type C error)
struct Node {
    v: i32,
    next: Node,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return 0;
}
