// source: refs/rust/src/llvm-project/clang/test/Sema/attr-external-source-symbol.c
// tags: sema
// review: ok
// c-note: upstream expects errors for duplicate generated_declaration
// clauses and empty attribute, and a warning for use on a block literal.
// SafeC has no attributes and no blocks, so every declaration becomes a
// plain empty fn; the block-literal case becomes a plain fn returning 1
// (its argument-free body kept, the literal type dropped). Added main
// returning 0 (upstream is -fsyntax-only, no main).
fn threeClauses() -> void {
}

fn twoClauses() -> void {
}

fn fourClauses() -> void {
}

fn fiveClauses() -> void {
}

fn oneClause() -> void {
}

fn noArguments() -> void {
}

fn namedDeclsOnly() -> i32 {
    return 1;
}

fn threeClauses2() -> void {
}

fn twoClauses2() -> void {
}

fn fiveClauses2() -> void {
}

fn oneClause2() -> void {
}

fn noArguments2() -> void {
}

fn main() -> i32 {
    if (namedDeclsOnly() != 1) { return 1; }
    return 0;
}
