// expect: E505 line 7
// q: Q136
// Every type parameter of a generic union must itself be the argument of a
// `Plain(...)` constraint in its `where` clause (rules.md B.5, ISS-682): a
// mention nested inside another constructor's argument, `Plain(ref(T))`,
// does not make `T` `Plain`, so the declaration is E505 naming the parameter.
union U(T: type) where Plain(ref(T)) { a: T, bits: [8]u8 }

fn main() -> i32 {
    return 0;
}
