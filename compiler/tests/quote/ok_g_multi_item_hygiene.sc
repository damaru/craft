// mode: run
// exit: 5
// q: Q152
comptime fn decls(name: token) -> token {
    return quote {
        fn helper() -> i32 { return 5; }
        fn $name() -> i32 { return helper(); }
    };
}

decls(public_entry);

fn main() -> i32 {
    return public_entry();
}
