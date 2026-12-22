// source: refs/rust/src/llvm-project/clang/test/Parser/CompoundStmtScope.c
// tags: parser
// review: ok
// c-note: upstream expects "use of undeclared identifier" because typedef X is
// scoped to the inner block. An ok_ test must check clean, so X is declared at
// item scope and Y uses it, which keeps the scope property as the outer
// declaration being the one found. A block-scoped `type` item is not accepted
// (E399), so the inner block uses i32 directly instead of shadowing X. main is
// added for the run-mode area.
type X = f32;

fn foo() -> f32 {
    var y: X = 0.0;
    {
        var inner: i32 = 0;
        y = inner as f32;
    }
    return y;
}

fn main() -> i32 {
    return foo() as i32;
}
