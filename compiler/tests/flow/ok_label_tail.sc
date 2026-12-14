// q: Q83
// `label: stmt` is a statement, not an expression (grammar.md §2.6), so a
// value-returning body that ends with one has no tail expression.  §8.2 still
// accepts such a block when every path ends in `return`: `done: return i;`
// diverges exactly as the bare `return i;` does, and the label is a wrapper
// around it, not a statement of its own.

fn direct() -> i32 {
    done: return 1;
}

fn after_jump(b: bool) -> i32 {
    var i: i32 = 0;

    if b {
        unsafe { goto done; }
    }
    i = 2;
    done: return i;
}

fn over_block() -> i32 {
    done: { return 3; }
}

fn over_if(c: bool) -> i32 {
    done: if c { return 4; } else { return 5; }
}

// `unsafe { ... }` in statement position is an expression statement over a
// block (parser, §1.3), so the divergence test has to look through it too:
// every path of the body ends in the `return` under the unsafe block.
fn unsafe_tail() -> i32 {
    unsafe { return 6; }
}

fn unsafe_if_tail(c: bool) -> i32 {
    unsafe {
        if c { return 7; } else { return 8; }
    }
}
