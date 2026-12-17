// ISS-197: spec/borrow-checker.md §10.3 says "A `while` with the literal
// condition `true` and no `break` that targets it has no exit edge", and
// §8.2 lets a block whose every path leaves it stand in value position without
// a tail.  A `while (true)` (or `for (;;)`) with no break that targets it is
// therefore a path terminator, in a function body, an `if` branch, a `match`
// arm and a nested block.  stmt_diverges had no loop case, so every shape
// below got the false E300 "block has no tail expression".
//
// `break` binding is the boundary: see err_while_true_break.sc.  The
// `for (;;)` spelling has no condition in the HIR (an absent condition is
// `true`, §8.5), and a `while` with a non-literal condition still needs a
// tail (err_while_true_break.sc).
// warn: lint:unreachable_code line 41
fn tail_while() -> i32 {
    while (true) {
        return 7;
    }
}

fn tail_for() -> i32 {
    for (;;) {
        return 9;
    }
}

fn if_branch(b: bool) -> i32 {
    const r: i32 = if b { while (true) { return 1; } } else { 2 };
    return r;
}

fn match_arm(n: i32) -> i32 {
    const r: i32 = match n {
        0 => { while (true) { return 3; } }
        default => { 4 }
    };
    return r;
}

fn nested_block() -> i32 {
    const r: i32 = { for (;;) { return 5; } };
    return r;
}

fn tail_break_is_inner() -> i32 {
    // The `break` binds to the inner loop; the outer `while (true)` still has
    // no exit edge.
    while (true) {
        while true {
            break;
        }
        return 6;
    }
}

fn main() -> i32 {
    if tail_while() != 7 { return 1; }
    if tail_for() != 9 { return 2; }
    if if_branch(true) != 1 { return 3; }
    if if_branch(false) != 2 { return 4; }
    if match_arm(0) != 3 { return 5; }
    if match_arm(1) != 4 { return 6; }
    if nested_block() != 5 { return 7; }
    if tail_break_is_inner() != 6 { return 8; }
    return 0;
}
