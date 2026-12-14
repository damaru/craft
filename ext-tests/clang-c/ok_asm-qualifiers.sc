// source: refs/rust/src/llvm-project/clang/test/Parser/asm-qualifiers.c
// tags: parser
// review: fixed dropped the stale "goto labels become plain returns of 0-shape" clause; the bodies are plain empty fns
// c-note: upstream verifies asm qualifier parsing: plain/volatile/inline/goto
// and underscore spellings, every permutation of the three qualifiers, and
// the expected-errors for unknown qualifiers, duplicates, and qualifiers on
// top-level asm. SafeC has no inline assembly and no asm qualifier grammar,
// so every asm statement (function-level, error cases, and the file-scope
// ones) is dropped; each function keeps its name and an empty body, the
// well-formed qualifier combinations are recorded in this note, and the
// goto labels (foo) disappear with the asm. ok_ must check clean, so the
// unknown/duplicate/top-level qualifier error cases are not
// reproduced as errors. main is added for the run-mode area (the C test has
// none) and calls all five functions.
fn qualifiers() -> void {
}

fn unknown_qualifiers() -> void {
}

fn underscores() -> void {
}

fn permutations() -> void {
}

fn duplicates() -> void {
}

fn main() -> i32 {
    qualifiers();
    unknown_qualifiers();
    underscores();
    permutations();
    duplicates();
    return 0;
}
