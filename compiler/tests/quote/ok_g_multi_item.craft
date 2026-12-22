// mode: run
// exit: 42
// q: Q152
comptime fn decls(name: token) -> token {
    return quote {
        const BASE: i32 = 40;
        fn $name() -> i32 { return BASE + 2; }
    };
}

decls(answer);

fn main() -> i32 {
    return answer();
}
