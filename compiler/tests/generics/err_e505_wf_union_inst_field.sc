// expect: E505 line 8
// q: Q136
// ISS-682: a generic union's fields are checked at its definition, and the
// type parameter carries `where Plain(T)`; instantiating `U` at `str` (a
// borrow) is E505 at the type expression naming `Plain(str)`.
union U(T: type) where Plain(T) { a: T, bits: [8]u8 }

struct W { u: U(str) }

fn main() -> i32 {
    return 0;
}
