// mode: run
// ISS-684: under the new rule an uncalled private inferred fn with an
// unsolved signature hole is generalised instead of reporting E311 at its
// definition (the hole becomes a type parameter; E311 surfaces at a call site
// that cannot infer it).
fn f() -> ptr _ { return null; }

fn g(x: ptr _) -> i32 {
    if x == null { return 1; }
    return 0;
}

fn h() -> ptr _ { return null; }

fn main() -> i32 { return 0; }
