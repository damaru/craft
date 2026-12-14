// source: refs/rust/src/llvm-project/clang/test/Sema/attr-self-alias.c
// tags: sema
// review: ok
// c-note: upstream expects an error: self_alias is declared weak and aliased
// to itself, an alias cycle (definition is part of a cycle). SafeC has no
// weak/alias attributes, so both are dropped and self_alias becomes a plain
// function returning 0 with an empty body, keeping the name and signature;
// dropping the self-alias is what makes the ok_ form well formed. main
// added calls it; the C test is -emit-llvm-only with no main.
fn self_alias() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (self_alias() != 0) { bad += 1; }
    return bad;
}
