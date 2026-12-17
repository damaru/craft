// q: Q149 Q83
// spec/language.md §8.2: "A block whose every path ends in `return`, `break`,
// `continue`, or a diverging call may stand in value position without a tail;
// it has no value and is accepted where any type is expected."  The call arm
// was missing from stmt.c's divergence test, so every body, branch, arm and
// nested block below got a false E300 "block has no tail expression".
//
// `trap(msg)` and `unreachable()` are the two callees translated C reaches
// (§13.1), and a function declared `diverges` (§6.3) is the general form: the
// marker is the contract, not the body (see err_diverge_ordinary.sc).
// warn: lint:unreachable_code line 37
struct S { x: i32 }

fn trap_body() -> i32 {
    trap("boom");
}

fn unreachable_body() -> i32 {
    unreachable();
}

fn marked() diverges {
    trap("marked");
}

fn marked_body() -> i32 {
    marked();
}

fn if_branch(b: bool) -> i32 {
    const r: i32 = if b { trap("then"); } else { 1 };
    return r;
}

fn if_both(b: bool) -> i32 {
    const r: i32 = if b { trap("then"); } else { trap("else"); };
    return r;
}

fn match_arm(n: i32) -> i32 {
    const r: i32 = match n { 0 => { unreachable(); } default => { 1 } };
    return r;
}

fn nested_block() -> i32 {
    const r: i32 = { trap("block"); };
    return r;
}

fn unsafe_block() -> i32 {
    const r: i32 = unsafe { trap("unsafe"); };
    return r;
}

fn struct_result() -> S {
    const s: S = { trap("s"); };
    return s;
}

fn break_value(b: bool) -> i32 {
    var n: i32 = 0;
    while n < 3 {
        n = n + 1;
        const r: i32 = if b { break; } else { 1 };
        return r;
    }
    return 0;
}

fn continue_value(b: bool) -> i32 {
    var n: i32 = 0;
    while n < 3 {
        n = n + 1;
        const r: i32 = if b { continue; } else { n };
        return r;
    }
    return 0;
}

fn main() -> i32 { return 0; }
