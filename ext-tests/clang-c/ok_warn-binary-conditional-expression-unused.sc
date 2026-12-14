// source: refs/rust/src/llvm-project/clang/test/Sema/warn-binary-conditional-expression-unused.c
// tags: sema
// review: ok
// c-note: upstream is -Wunused-value -verify on GNU `a ?: b` (binary
// conditional, = a ? a : b with a evaluated once) plus the plain
// ternary: warns "expression result unused" on exactly 4 of 8 lines --
// `a ?: b`, `a ? a : b`, `++a ?: b`, `++a ? a : b` -- and stays silent
// on the 4 lines whose else arm is `++b`. So the rule ignores side
// effects in the condition (`++a` still warns) and warns iff neither
// result arm has a side effect. SafeC has no `?:` form and a bare
// ternary with a side-effecting arm cannot sequence the `++`, so each
// line becomes if/else statements (the condition's `++a` sequenced
// before it, the else arm's `++b` sequenced inside the else arm, which
// never runs here since a != 0) with the warn decision counted by
// warns() and its result sunk into an `if (sink == -999)` guard so no
// value is dropped. Uninitialised C a/b are seeded (a=1, b=2; a
// deliberate choice). main already exists upstream; it returns 1 iff
// the count is not 4 or the final (a, b) is not (5, 2).
fn warns(then_se: i32, else_se: i32) -> i32 {
    if (then_se != 0 || else_se != 0) { return 0; }
    return 1;
}

fn main() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    var sink: i32 = 0;
    var n: i32 = 0;
    if (a != 0) { sink = a; } else { sink = b; }
    n += warns(0, 0);
    if (a != 0) { sink = a; } else { sink = b; }
    n += warns(0, 0);
    if (a != 0) { sink = a; } else { b += 1; sink = b; }
    n += warns(0, 1);
    if (a != 0) { sink = a; } else { b += 1; sink = b; }
    n += warns(0, 1);
    a += 1;
    if (a != 0) { sink = a; } else { sink = b; }
    n += warns(0, 0);
    a += 1;
    if (a != 0) { sink = a; } else { sink = b; }
    n += warns(0, 0);
    a += 1;
    if (a != 0) { sink = a; } else { b += 1; sink = b; }
    n += warns(0, 1);
    a += 1;
    if (a != 0) { sink = a; } else { b += 1; sink = b; }
    n += warns(0, 1);
    if (sink == -999) { return -1; }
    if (n != 4) { return 1; }
    if (a != 5 || b != 2) { return 1; }
    return 0;
}
