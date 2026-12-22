// mode: run
// exit: 0
// A user struct named Tokens is an ordinary runtime type; only std/meta.Tokens
// is compile-time-only.
struct Tokens { n: i32 }

fn get(t: Tokens) -> i32 { return t.n; }

fn main() -> i32 {
    const t = Tokens { n: 7 };
    const N: usize = sizeof(Tokens);
    if N == 0 { return 1; }
    return get(t) - 7;
}
