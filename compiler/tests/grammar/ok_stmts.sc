// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// grammar.md 2.6-2.7: every statement form (parse only; the gated ones are X_UNSUPPORTED in the dump).
fn tail() -> i32 {
    1 + 2
}

fn all(n: i32, k: u8) -> i32 {
    ;
    const a: i32 = 1;
    var b = 2;
    var z: u8;
    const _ = n;
    var (p, q) = n;
    const ((r, s), t): (i32, i32) = n;
    var (u, _, w,) = n;
    b = 3;
    b += 1;
    b -= 1;
    b *= 2;
    b /= 2;
    b %= 5;
    b &= 6;
    b |= 1;
    b ^= 3;
    b <<= 1;
    b >>= 1;
    n.f[2] = 4;
    f(a, b);
    {
        const inner: i32 = 0;
    }
    unsafe {
        asm("nop");
        asm("mov %0, %1", a, b);
        goto done;
    }
    done: f();
    if a == 1 {
        b = 1;
    } else if a == 2 {
        b = 2;
    } else {
        b = 3;
    }
    match n {
        1 => { f(); }
        -2 => { f(); },
        3 if a > 0 => { f(); }
        4 => f(),
        default => { f(); }
    }
    while a < 10 {
        a += 1;
        if a == 5 {
            continue;
        }
        break;
    }
    while a < 10 decreases(10 - a) {
        a += 1;
    }
    for i in 0..n {
        f(i);
    }
    for i in 0..=n decreases(n - i) {
        f(i);
    }
    for x in items {
        f(x);
    }
    for (var i: i32 = 0; i < n; i += 1) {
        f(i);
    }
    for (;;) {
        break;
    }
    for (i = 0; ; ) decreases(n) {
        break;
    }
    outer: while a < 3 {
        break outer;
    }
    inner: for i in 0..3 {
        continue inner;
    }
    scope {
        f();
    }
    scope timeout(5) {
        f();
    }
    defer {
        f();
    }
    defer (e) {
        f();
    }
    fn helper() -> i32 {
        return 1;
    }
    struct Local {
        x: i32,
    }
    if a == 1 {
        1
    }
    return b;
}

fn tail_block(n: i32) -> i32 {
    while n < 3 {
        n += 1;
    }
    n
}
