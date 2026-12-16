// expect: E505 line 7
// q: Q136
// Every type parameter of a generic union must itself be the argument of a
// `Copy(...)` constraint in its `where` clause (rules.md B.5): a mention
// nested inside another constructor's argument, `Copy(ref(T))`, does not make
// `T` `Copy`, so the declaration is E505 naming the parameter.
union U(T: type) where Copy(ref(T)) { a: T, bits: [8]u8 }

fn main() -> i32 {
    return 0;
}
