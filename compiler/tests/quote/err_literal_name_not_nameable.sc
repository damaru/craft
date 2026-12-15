// expect: E200 line 13 col 12
// q: Q152
comptime fn decls(name: token) -> token {
    return quote {
        fn hidden() -> i32 { return 1; }
        fn $name() -> i32 { return hidden(); }
    };
}

decls(public_entry);

fn main() -> i32 {
    return hidden() + public_entry();
}
