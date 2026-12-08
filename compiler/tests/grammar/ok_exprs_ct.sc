// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// The compile-time forms the prototype models (parse only: --dump would expand them).
fn @ each(items: token, body: token) -> token {
    return quote {
        $body;
    };
}

fn @ make(n: i32) -> token {
    const t = quote { const x: i32 = $n; };
    const e = quote { $n + 1 };
    const u = quote { { f($n, (a) => { g(); }); } };
    return t;
}

fn main() -> i32 {
    when (1 == 1) { f(); } else when (2 == 2) { g(); } else { h(); }
    each([1, 2, 3], (p) => { f(p); });
    const l = [1, 2, 3];
    const a = [3]i32{ 1, 2, 3 };
    return 0;
}

when (1 == 1) { fn x() -> void { } } else { fn y() -> void { } }
