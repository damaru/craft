// source: refs/rust/src/llvm-project/clang/test/Sema/warn-tentative-defn-compat.c
// tags: sema
// review: fixed i/j to const so reads no longer need unsafe (E401)
// c-note: upstream is -verify for -Wtentative-definition-compat: duplicate
// tentative definitions warn in C++ (redefinition errors there), and extern
// followed by a definition is fine. This ok_ translation keeps the C shapes
// that check clean: one definition per name (i twice becomes one const, j
// keeps its initialised definition, and k and a keep theirs; none is ever
// written, so all four are read-only const items). main is added for the run-mode area.
const i: i32 = 0;
const j: i32 = 12;
const k: i32 = 12;
const a: i32 = 12;

fn main() -> i32 {
    return i + j + k + a - 36;
}
