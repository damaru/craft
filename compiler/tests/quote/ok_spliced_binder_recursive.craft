// mode: run
// exit: 6
// q: Q44 Q108 Q152
// A spliced `var` binder and token-valued quote helper recurse over a rest
// argument, emitting one assignment per argument with the rest shrinking.
comptime fn add_each(t: token, first: expr, rest: ...expr) -> stmt {
    if rest.len == 0 {
        return quote { $t = $t + $first; };
    }
    return quote {
        $t = $t + $first;
        add_each(t, $rest);
    };
}

macro add_all(xs: ...expr) -> stmt {
    const t: token = quote { total };
    return quote {
        {
            var total: i32 = 0;
            add_each(t, $xs);
        }
    };
}

fn main() -> i32 {
    var total: i32 = 0;
    add_all(1, 2, 3);
    return total;
}
