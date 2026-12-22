// source: refs/rust/src/llvm-project/clang/test/C/C23/n2826.c
// tags: conformance c23
// review: ok
// c-note: upstream switches over enum E {Zero,One,Two} returning 0/1/2 and
// then calls undeclared unreachable() (expected-error); under c23 the
// switch is exhaustive so the epilog is LLVM unreachable. An ok_ file must
// be well formed, so the undeclared call becomes a `default` arm returning
// -1 (the value the c23 epilogue would never produce), keeping all three
// case returns. `test` is reserved, renamed test_fn. main is added
// (upstream C has none) and checks each enumerator.
enum E { Zero, One, Two }

fn test_fn(e: E) -> i32 {
    match (e as i32) {
        0 => { return 0; }
        1 => { return 1; }
        2 => { return 2; }
        default => { return -1; }
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fn(E.Zero) != 0) { bad += 1; }
    if (test_fn(E.One) != 1) { bad += 1; }
    if (test_fn(E.Two) != 2) { bad += 1; }
    return bad;
}
