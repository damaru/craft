// source: refs/rust/src/llvm-project/clang/test/Sema/attr-decl-after-definition-std.c
// tags: sema conformance
// review: fixed blob kept its C void return instead of returning 0
// c-note: upstream expects warnings: frob is defined, then redeclarations
// add [[deprecated]]/[[nodiscard]]/[[maybe_unused]] (uses then warn), and a
// GNU __attribute__((deprecated)) redeclaration of blob after its definition
// warns "attribute declaration must precede definition" (only the standard
// [[...]] spelling is allowed after). An ok_ test must check clean, so
// SafeC has no standard/GNU attributes and no redeclarations: frob is one
// plain fn, blob keeps its single definition and the late GNU attribute
// decl is dropped. Use sites stay ordinary calls (no deprecation/nodiscard
// warning). main is added for run mode; the C test has none.
fn frob(x: i32) -> i32 {
    return x;
}

fn use1() -> i32 {
    return frob(0);
}

fn use2() -> i32 {
    return frob(0);
}

fn blob() -> void {
}

fn main() -> i32 {
    if (use1() != 0) { return 1; }
    if (use2() != 0) { return 2; }
    blob();
    if (frob(42) != 42) { return 4; }
    return 0;
}
