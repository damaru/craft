// source: refs/rust/src/llvm-project/clang/test/Parser/control-scope.c
// tags: parser c90
// review: ok
// c-note: upstream is -std=c90 -verify: f(z) uses sizeof(enum{a}) in the
// if condition and again in the return, and clang warns the second bare
// enum redefines enumerator 'a'. An ok_ test must check clean, so the
// duplicate bare enum is made well formed: a single file-scope enum e_z
// {a} is declared once (block-scoped type is E399, so the enum cannot stay
// inside f) and both sizeof expressions are replaced by the constant 4
// (sizeof(enum{a}) == sizeof(int)). f keeps its shape: if (z+4 != 0) return 1+4.
// main added (upstream has no main) calling f(0)==5 and f(-4)==0.
enum e_z { a }

fn f(z: i32) -> i32 {
    if (z + 4 != 0) { return 1 + 4; }
    return 0;
}

fn main() -> i32 {
    if (f(0) != 5) { return 1; }
    if (f(-4) != 0) { return 1; }
    if (e_z.a as i32 != 0) { return 1; }
    return 0;
}
