// q: Q53 Q143 Q57
// §10.9/Q143: `&G` of a top-level `const` has type `ref(static, T)` and the
// static lifetime outlives every body lifetime. A top-level `const` must be
// `Sync`; a structurally `Sync` type (integers and a struct of them) passes.
const G: i32 = 5;

struct Row { a: i32 }

const P: Row = Row { a: 1 };

fn share() -> ref(static, i32) { return &G; }

fn read() -> i32 {
    const r: ref(i32) = &G;
    const p: ref(static, Row) = &P;
    return *r + p.a;
}

fn main() -> i32 { return 0; }
