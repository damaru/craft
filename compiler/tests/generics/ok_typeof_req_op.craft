// mode: run
// q: Q199
// `typeof` in a requirement operation's signature: the operand is the
// operation's own parameter `x: T`, whose type is known while the requirement
// is elaborated, so the return type `typeof(x)` is spelled and accepted for
// both an abstract `T` and a shared borrow of it.
pub requirement Inc(T: type) {
    fn step(x: T) -> typeof(x);
    fn peek(x: ref(T)) -> typeof(x);
}

fn main() -> i32 {
    return 0;
}
