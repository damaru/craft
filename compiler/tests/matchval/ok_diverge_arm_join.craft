// q: Q149
// An arm that cannot fall through contributes no value to the match's type
// (Q149, no bottom type): its void result must not be joined with the arms
// that do produce a value, wherever it is written in the arm list.
fn first(n: i32) -> i32 {
    return match n {
        1 => { return 7; }
        default => 2,
    };
}

fn last(n: i32) -> i32 {
    return match n {
        1 => 1,
        default => { return 0; }
    };
}

fn middle(n: i32) -> i32 {
    return match n {
        1 => 1,
        2 => { return 2; }
        default => 3,
    };
}

fn assigned(n: i32) -> i32 {
    var out: i32 = 0;
    out = match n {
        1 => { return 1; }
        default => 4,
    };
    return out;
}

