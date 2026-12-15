// expect: E300 line 17 col 26
// expect: E300 line 21 col 32
// expect: E300 line 27 col 34
// expect: E300 line 36 col 41
// expect: E300 line 42 col 28
// expect: E300 line 48 col 39
// expect: E300 line 56 col 32
// ISS-197 boundary: a `while (true)` with a `break` that targets it does NOT
// end the path; the loop has an exit edge (spec/borrow-checker.md §10.3), so
// a body whose last statement is that loop still needs a tail (E300).  An
// unlabelled break targets the innermost loop, a labelled one its label; the
// shapes below cover an arm of an `if`, a `match` arm, a value block, a
// labelled break and a labelled break from a nested loop.  A `while` whose
// condition is not the literal `true` is never an exit-less loop either.
//
// Expected diagnostics are filled in below.
fn direct_break() -> i32 {
    while (true) { break; }
}

fn break_in_if(b: bool) -> i32 {
    while (true) {
        if b { break; }
    }
}

fn break_in_match(n: i32) -> i32 {
    while (true) {
        match n {
            0 => { break; }
            default => { }
        }
    }
}

fn break_in_value_block(b: bool) -> i32 {
    while (true) {
        const r: i32 = if b { break; } else { 1 };
    }
}

fn labelled_break() -> i32 {
    outer: while true {
        break outer;
    }
}

fn labelled_break_from_inner() -> i32 {
    outer: while true {
        while true {
            break outer;
        }
    }
}

fn non_literal(b: bool) -> i32 {
    while b { return 0; }
}

fn main() -> i32 { return 0; }
