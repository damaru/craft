// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate.c
// tags: sema arm64 inline-asm
// review: fixed t/r/p -> const (only the dropped asm wrote them, so they are read-only, E401)
// c-note: upstream (-verify, arm64) has globals t/r/p and foo() with a
// single __asm__ __volatile__ "stxr" whose %w modifier on the unsigned
// output t draws an expected-warning (value size mismatch) plus a note.
// SafeC has no inline assembly: the asm statement is dropped and foo
// keeps its `return 1`. The unsigned globals become c_uint items t and
// r; the unsigned* p becomes an i32 handle (ptr variables/parameters do
// not lower, and null to a ptr param does not lower). main added (C has
// none) calling foo and checking the globals stayed zero.
const t: c_uint = 0;
const r: c_uint = 0;
const p: i32 = 0;

fn foo() -> i32 {
    return 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 1) { bad += 1; }
    var zero: c_uint = 0;
    if (t != zero) { bad += 1; }
    if (r != zero) { bad += 1; }
    if (p != 0) { bad += 1; }
    return bad;
}
